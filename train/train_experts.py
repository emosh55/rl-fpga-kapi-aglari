"""E2: PPO ustalarini egitir, son test kumesinde (20000-20099) R_usta ve R_rastgele olcer."""
import argparse, json, os, subprocess, time
import numpy as np
import torch as th
import gymnasium as gym
from stable_baselines3 import PPO
from stable_baselines3.common.env_util import make_vec_env
from stable_baselines3.common.vec_env import VecNormalize
from stable_baselines3.common.callbacks import BaseCallback
import swingup  # noqa: F401  (CartPoleSwingUp-v0 kaydi)
import pendubot  # noqa: F401  (Pendubot-v0 kaydi)
import pendubot_dr  # noqa: F401  (PendubotT6R-v0 kaydi)

TEST_SEEDS = range(20000, 20100)  # son test kumesi: model seciminde asla kullanilmaz


def lin(v):  # RL Zoo'daki lin_<v>
    return lambda p: p * v


def play(env, seed, policy):
    obs, _ = env.reset(seed=seed)
    env.action_space.seed(seed)
    total, done = 0.0, False
    while not done:
        obs, r, term, trunc, _ = env.step(policy(obs))
        total += r
        done = term or trunc
    return total


def evaluate(model, task, norm):
    env = gym.make(task)

    def expert(obs):
        o = norm.normalize_obs(obs) if norm is not None else obs
        a, _ = model.predict(o, deterministic=True)
        return int(a)

    r_usta = [play(env, s, expert) for s in TEST_SEEDS]
    r_rast = [play(env, s, lambda _o: env.action_space.sample()) for s in TEST_SEEDS]
    return r_usta, r_rast


class Ilerleme(BaseCallback):
    """Her `her` adimda bir satir: adim (bu learn() cagrisinin basindan), son 100 bolumun ortalama odulu, gecen sure;
    tani=True ise son PPO guncellemesinin aciklanan varyansi (ev), yaklasik KL ve kirpma orani da (egitimi degistirmez)."""

    def __init__(self, toplam, her=100_000, etiket="", tani=False):
        super().__init__()
        self.toplam, self.her, self.etiket, self.tani, self.t0 = toplam, her, etiket, tani, time.time()

    def _on_training_start(self):
        self.bas = self.num_timesteps
        self.sonraki = self.bas + self.her

    def _on_step(self):
        if self.num_timesteps >= self.sonraki:
            self.sonraki += self.her
            ep = [e["r"] for e in self.model.ep_info_buffer]
            ort = f"{np.mean(ep):.1f}" if ep else "-"
            ek = ""
            if self.tani:
                v = self.model.logger.name_to_value
                ek = "".join(f"  {k} {v[n]:.3g}" for k, n in (("ev", "train/explained_variance"),
                             ("kl", "train/approx_kl"), ("kirpma", "train/clip_fraction")) if n in v)
            print(f"  {self.etiket}adim {self.num_timesteps - self.bas}/{self.toplam}  ort_odul {ort}{ek}  "
                  f"{(time.time() - self.t0) / 60:.1f} dk", flush=True)
        return True


def main():
    p = argparse.ArgumentParser()
    p.add_argument("task", choices=["CartPole-v1", "Acrobot-v1", "LunarLander-v3", "CartPoleSwingUp-v0", "Pendubot-v0", "PendubotT6-v0", "PendubotT6R-v0", "PendubotT6R5-v0"])
    p.add_argument("--seed", type=int, default=0)
    p.add_argument("--adim", type=int, default=0, help="egitim adimi (0 = gorevin varsayilani; yalnizca LunarLander ve swing-up)")
    a = p.parse_args()
    os.makedirs("data/experts", exist_ok=True)
    os.makedirs("results", exist_ok=True)
    t0 = time.time()
    ek_json = {}

    if a.task == "CartPole-v1":
        name = "cartpole"
        env = make_vec_env(a.task, n_envs=8, seed=a.seed)
        model = PPO("MlpPolicy", env, n_steps=32, batch_size=256, gae_lambda=0.8,
                    gamma=0.98, n_epochs=20, ent_coef=0.0, learning_rate=lin(1e-3),
                    clip_range=lin(0.2), seed=a.seed, device="cpu", verbose=0)
        model.learn(100_000)
        norm = None
    elif a.task == "LunarLander-v3":
        # RL Zoo PPO ayarlari (LunarLander); gozlem normalizasyonu yok. Box2D gerekir: pip install "gymnasium[box2d]==1.4.0"
        name = "lunarlander"
        env = make_vec_env(a.task, n_envs=16, seed=a.seed)
        model = PPO("MlpPolicy", env, n_steps=1024, batch_size=64, gae_lambda=0.98, gamma=0.999,
                    n_epochs=4, ent_coef=0.01, seed=a.seed, device="cpu", verbose=0)
        adim = a.adim or 1_000_000
        print(f"LunarLander ustasi egitiliyor: {adim} adim, 100k adimda bir satir", flush=True)
        model.learn(adim, callback=Ilerleme(adim))
        norm = None
    elif a.task == "CartPoleSwingUp-v0":
        # Bulut on denemesiyle (train/swingup_ppo.py, test R 454.7) ayni ayarlar; 2M adim, CPU.
        name = "swingup"
        env = VecNormalize(make_vec_env(a.task, n_envs=16, seed=a.seed), norm_reward=True)
        model = PPO("MlpPolicy", env, n_steps=256, batch_size=256, gae_lambda=0.95, gamma=0.99, n_epochs=10,
                    ent_coef=0.0, learning_rate=3e-4, seed=a.seed, device="cpu", verbose=0)
        adim = a.adim or 2_000_000
        print(f"Swing-up ustasi egitiliyor: {adim} adim, 100k adimda bir satir", flush=True)
        model.learn(adim, callback=Ilerleme(adim))
        env.training = False
        env.norm_reward = False
        env.save(f"data/experts/{name}_s{a.seed}_vecnormalize.pkl")
        norm = env
    elif a.task in ("Pendubot-v0", "PendubotT6-v0"):
        # Swing-up ile ayni PPO ayarlari, gamma 0.995 (1000 adimlik bolum); varsayilan 5M adim, CPU.
        name = "pendubot" if a.task == "Pendubot-v0" else "pendubot_t6"
        env = VecNormalize(make_vec_env(a.task, n_envs=16, seed=a.seed), norm_reward=True)
        model = PPO("MlpPolicy", env, n_steps=256, batch_size=256, gae_lambda=0.95, gamma=0.995, n_epochs=10,
                    ent_coef=0.0, learning_rate=3e-4, seed=a.seed, device="cpu", verbose=0)
        adim = a.adim or 5_000_000
        print(f"Pendubot ustasi egitiliyor: {adim} adim, 100k adimda bir satir", flush=True)
        model.learn(adim, callback=Ilerleme(adim))
        env.training = False
        env.norm_reward = False
        env.save(f"data/experts/{name}_s{a.seed}_vecnormalize.pkl")
        norm = env
    elif a.task == "PendubotT6R-v0":
        # Gurbuz usta: 6 Nm nominal ustadan (ayni PPO ayarlari) baslayip rastgele bozulmali ortamda (train/pendubot_dr.py)
        # egitime devam; varsayilan 20M adim, CPU. VecNormalize istatistikleri nominal ustanin degerlerinde DONDURULUR
        # (training=False; odul olcekleme de ayni sabit istatistikle surer): bulut denemesinde istatistikler guncellenince
        # ortalama bolum odulu 100k adimda 164'ten 38'e coktu, dondurulunca 600k adim boyunca 480-550'de kaldi.
        name = "pendubot_t6r"
        venv = make_vec_env(a.task, n_envs=16, seed=a.seed)
        env = VecNormalize.load(f"data/experts/pendubot_t6_s{a.seed}_vecnormalize.pkl", venv)
        env.training = False
        env.norm_reward = True
        model = PPO.load(f"data/experts/ppo_pendubot_t6_s{a.seed}", env=env, device="cpu")
        adim = a.adim or 20_000_000
        print(f"Gurbuz Pendubot ustasi (nominal ustadan devam) egitiliyor: {adim} adim, 100k adimda bir satir", flush=True)
        model.learn(adim, callback=Ilerleme(adim))
        env.training = False
        env.norm_reward = False
        env.save(f"data/experts/{name}_s{a.seed}_vecnormalize.pkl")
        norm = env
    elif a.task == "PendubotT6R5-v0":
        # Gurbuz usta 500 Hz: 100 Hz gurbuz ustadan (pendubot_t6r) devam, ayni bozulmali ortam ama eylem basina 1 alt adim
        # (train/pendubot_dr.py PendubotDR500). Her sey SANIYE cinsinden 100 Hz egitimle ayni kalsin diye: gamma 0.995 ->
        # 0.995^(1/5), GAE lambda 0.95 -> 0.95^(1/5), n_steps 256 -> 1280 (guncelleme basina ayni 2.56 s), batch_size
        # 256 -> 1280 (guncelleme basina ayni 16 x 10 = 160 gradyan adimi). VecNormalize nominal ustanin istatistiklerinde donuk.
        # 1. deneme (2cce45d: lambda 0.95, batch 256 -> guncelleme basina 5 kat gradyan adimi, lr 3e-4, clip 0.2): ilk 2M
        # adimda 720 -> 361 coktu, toparlanmadi. 2. deneme (bu): once ISINMA adim yalnizca deger agi (politika donuk), sonra
        # clip 0.1, target_kl 0.02, ogrenme hizi PB5_LR (train/pendubot_500.sh iki varyanti paralel kosar: 1e-4 ve 3e-4).
        # Durma kurali (on tahmin docs/pendubot_500b_tahmin.md): isinmadan sonraki 5M adimda son 100 bolumun ortalamasi
        # < 600 ise egitim durur, json'a "durdu": true. Dogrulama: isinma sonunda ve her PB5_DOG_HER adimda belirlenimci
        # politika 20 sabit dogrulama bolumunde (tohum 30000-30019; egitim, durum toplama 0-, DAgger 1000-, secim 10000- ve
        # test 20000- tohumlarindan ayri); en iyi dogrulama puanli agirliklar usta olarak kaydedilir (son hali _son.zip).
        lr = float(os.environ.get("PB5_LR", 1e-4))
        name = "pendubot_t6r5" + os.environ.get("PB5_EK", "")
        venv = make_vec_env(a.task, n_envs=16, seed=a.seed)
        env = VecNormalize.load(f"data/experts/pendubot_t6r_s{a.seed}_vecnormalize.pkl", venv)
        env.training = False
        env.norm_reward = True
        ayar = {"gamma": 0.995 ** 0.2, "gae_lambda": 0.95 ** 0.2, "n_steps": 1280, "batch_size": 1280,
                "learning_rate": lr, "clip_range": 0.1, "target_kl": 0.02}
        model = PPO.load(f"data/experts/ppo_pendubot_t6r_s{a.seed}", env=env, device="cpu", custom_objects=ayar)
        etkin = {"gamma": model.gamma, "gae_lambda": model.gae_lambda, "n_steps": model.n_steps,
                 "batch_size": model.batch_size, "learning_rate": model.lr_schedule(1.0),
                 "clip_range": model.clip_range(1.0), "target_kl": model.target_kl, "n_epochs": model.n_epochs,
                 "ent_coef": model.ent_coef, "n_envs": model.n_envs}
        for k, v in ayar.items():
            assert abs(etkin[k] - v) < 1e-12, f"PPO ayari uygulanmadi: {k} = {etkin[k]}, istenen {v}"
        adim = a.adim or 40_000_000
        isinma = int(os.environ.get("PB5_ISINMA", 2_000_000))
        esik_adim, esik = int(os.environ.get("PB5_ESIK_ADIM", 5_000_000)), float(os.environ.get("PB5_ESIK", 600))
        dog_her = int(os.environ.get("PB5_DOG_HER", 2_500_000))
        DOG_SEEDS = range(30000, 30020)
        pol = list(model.policy.mlp_extractor.policy_net.parameters()) + list(model.policy.action_net.parameters())
        print(f"Gurbuz Pendubot ustasi 500 Hz, 2. deneme, ogrenme hizi {lr:g}: {isinma} adim yalnizca deger agi, sonra "
              f"{adim} adim; {esik_adim} adimda ort_odul < {esik} ise durur; her {dog_her} adimda dogrulama", flush=True)
        print("  etkin PPO ayarlari: " + ", ".join(f"{k} {v:.6g}" if isinstance(v, float) else f"{k} {v}"
                                                    for k, v in etkin.items()), flush=True)

        def dogrula():
            envs = [gym.make(a.task) for _ in DOG_SEEDS]
            obs = np.stack([e.reset(seed=s)[0] for e, s in zip(envs, DOG_SEEDS)])
            R, bitti = np.zeros(len(envs)), np.zeros(len(envs), bool)
            while not bitti.all():
                eylem, _ = model.predict(env.normalize_obs(obs), deterministic=True)
                for i, e in enumerate(envs):
                    if not bitti[i]:
                        o, r, te, tr, _ = e.step(int(eylem[i]))
                        obs[i], R[i], bitti[i] = o, R[i] + r, te or tr
            return float(R.mean())

        for q in pol:
            q.requires_grad_(False)
        w0 = [q.detach().clone() for q in pol]
        model.learn(isinma, callback=Ilerleme(isinma, etiket="isinma ", tani=True))
        assert all(th.equal(q, q0) for q, q0 in zip(pol, w0)), "isinmada politika agirliklari degisti"
        for q in pol:
            q.requires_grad_(True)

        class Durma(BaseCallback):
            def __init__(self):
                super().__init__()
                self.bas, self.durdu = None, False

            def _on_step(self):
                if self.bas is None:
                    self.bas = self.num_timesteps
                ep = [e["r"] for e in self.model.ep_info_buffer]
                if self.num_timesteps - self.bas >= esik_adim and ep:
                    if np.mean(ep) < esik:
                        self.durdu = True
                        print(f"DURMA KURALI: {esik_adim} adimda ort_odul {np.mean(ep):.1f} < {esik}, egitim durdu", flush=True)
                        return False
                    print(f"  durma kurali denetlendi: {esik_adim} adimda ort_odul {np.mean(ep):.1f} >= {esik}, devam",
                          flush=True)
                    self.bas = float("inf")   # kural yalnizca bir kez denetlenir
                return True

        class Dogrulama(BaseCallback):
            def __init__(self):
                super().__init__()
                self.kayit, self.en_iyi, self.en_iyi_w = [], -np.inf, None

            def _olc(self):
                n = self.num_timesteps - self.bas
                R = dogrula()
                if R > self.en_iyi:
                    self.en_iyi, self.en_iyi_adim = R, n
                    self.en_iyi_w = {k: v.detach().clone() for k, v in self.model.policy.state_dict().items()}
                self.kayit.append([n, R])
                print(f"  dogrulama adim {n}: R {R:.1f} (en iyi {self.en_iyi:.1f}, adim {self.en_iyi_adim})", flush=True)

            def _on_training_start(self):
                self.bas = self.num_timesteps
                self.sonraki = self.bas + dog_her
                self._olc()   # adim 0 = isinma sonu = politika henuz 100 Hz ustayla ayni

            def _on_step(self):
                if self.num_timesteps >= self.sonraki:
                    self.sonraki += dog_her
                    self._olc()
                return True

            def _on_training_end(self):
                if not dur.durdu and self.kayit[-1][0] != self.num_timesteps - self.bas:
                    self._olc()

        dur, dog = Durma(), Dogrulama()
        model.learn(adim, callback=[Ilerleme(adim, tani=True), dur, dog], reset_num_timesteps=False)
        model.save(f"data/experts/ppo_{name}_s{a.seed}_son")
        if not dur.durdu:
            model.policy.load_state_dict(dog.en_iyi_w)
        env.training = False
        env.norm_reward = False
        env.save(f"data/experts/{name}_s{a.seed}_vecnormalize.pkl")
        norm = env
        ek_json = {"deneme": 2, "lr": lr, "isinma": isinma, "durdu": dur.durdu, "ayar": etkin, "dogrulama": dog.kayit,
                   "dogrulama_tohum": "30000-30019", "dogrulama_en_iyi": dog.en_iyi,
                   "en_iyi_adim": int(dog.en_iyi_adim)}
    else:
        name = "acrobot"
        env = VecNormalize(make_vec_env(a.task, n_envs=16, seed=a.seed))
        model = PPO("MlpPolicy", env, n_steps=256, gae_lambda=0.94, gamma=0.99,
                    n_epochs=4, ent_coef=0.0, seed=a.seed, device="cpu", verbose=0)
        model.learn(1_000_000)
        env.training = False      # etiket sorarken ve degerlendirirken istatistikler sabit
        env.norm_reward = False
        env.save(f"data/experts/{name}_s{a.seed}_vecnormalize.pkl")
        norm = env

    model.save(f"data/experts/ppo_{name}_s{a.seed}")
    if ek_json.get("durdu"):
        r_usta, r_rast = [float("nan")], [float("nan")]
    else:
        r_usta, r_rast = evaluate(model, a.task, norm)
    commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"],
                            capture_output=True, text=True).stdout.strip() or "yok"
    out = {
        "task": a.task, "seed": a.seed, "commit": commit,
        "R_usta": float(np.mean(r_usta)), "R_usta_std": float(np.std(r_usta)),
        "R_rastgele": float(np.mean(r_rast)), "R_rastgele_std": float(np.std(r_rast)),
        "test_seeds": "20000-20099", "sure_dk": round((time.time() - t0) / 60, 1), **ek_json,
    }
    with open(f"results/expert_{name}_s{a.seed}.json", "w") as f:
        json.dump(out, f, indent=2)
    with open("results/log.md", "a") as f:
        f.write(f"- {time.strftime('%Y-%m-%d')} usta {a.task} tohum {a.seed}"
                + (f" (lr {ek_json['lr']:g}, durdu {ek_json['durdu']})" if "lr" in ek_json else "")
                + f": R_usta {out['R_usta']:.2f}, R_rastgele {out['R_rastgele']:.2f} ({commit})\n")
    print(json.dumps({k: v for k, v in out.items() if k not in ("dogrulama", "ayar")}, indent=2))  # tamami json'da


if __name__ == "__main__":
    main()
