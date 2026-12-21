"""E3: Usta durumlarini ve eylem olasiliklarini kaydeder, boyut basina termometre esiklerini secer."""
import argparse, json, os
import numpy as np
import gymnasium as gym
import torch
from stable_baselines3 import PPO
from stable_baselines3.common.vec_env import VecNormalize, DummyVecEnv
import swingup  # noqa: F401  (CartPoleSwingUp-v0 kaydi)
import pendubot  # noqa: F401  (Pendubot-v0 kaydi)
import pendubot_dr  # noqa: F401  (PendubotT6R-v0 kaydi: rastgele bozulmali egitim)

NAMES = {"CartPole-v1": "cartpole", "Acrobot-v1": "acrobot", "LunarLander-v3": "lunarlander",
         "CartPoleSwingUp-v0": "swingup", "Pendubot-v0": "pendubot", "PendubotT6-v0": "pendubot_t6",
         "PendubotT6R-v0": "pendubot_t6r", "PendubotT6R5-v0": "pendubot_t6r5"}
VN_TASKS = {"Acrobot-v1", "CartPoleSwingUp-v0", "Pendubot-v0", "PendubotT6-v0", "PendubotT6R-v0", "PendubotT6R5-v0"}  # gozlem normalizasyonlu ustalar


def load_expert(task, seed):
    name = NAMES[task]
    model = PPO.load(f"data/experts/ppo_{name}_s{seed}", device="cpu")
    norm = None
    if task in VN_TASKS:
        norm = VecNormalize.load(f"data/experts/{name}_s{seed}_vecnormalize.pkl",
                                 DummyVecEnv([lambda: gym.make(task)]))
        norm.training = False
        norm.norm_reward = False
    return model, norm


def expert_probs(model, norm, X):
    """Ham durumlar (N, boyut) -> ustanin eylem olasiliklari (N, eylem)."""
    o = norm.normalize_obs(X) if norm is not None else X
    with torch.no_grad():
        dist = model.policy.get_distribution(torch.as_tensor(o, dtype=torch.float32))
        return dist.distribution.probs.numpy()


def encode(x, T):
    """Sozlesme: once float32, sonra x > t; sira once boyut, sonra kucukten buyuge esik."""
    x = np.asarray(x, dtype=np.float32)
    return (x[:, :, None] > T[None]).reshape(len(x), -1)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("task", choices=list(NAMES))
    p.add_argument("--seed", type=int, default=0, help="ustanin tohumu")
    p.add_argument("--n_states", type=int, default=50_000)
    p.add_argument("--k", type=int, default=16, help="boyut basina esik")
    a = p.parse_args()
    name = NAMES[a.task]
    model, norm = load_expert(a.task, a.seed)
    env = gym.make(a.task)

    # Bolum tohumlari 0'dan baslar; model secimi (10000+) ve son test (20000+) kumelerine girmez.
    X, ep = [], 0
    while len(X) < a.n_states:
        assert ep < 10_000, "tohumlar model secimi kumesine tasti"
        obs, _ = env.reset(seed=ep)
        done = False
        while not done:
            X.append(obs)
            pr = expert_probs(model, norm, obs[None].astype(np.float32))[0]
            obs, _, term, trunc, _ = env.step(int(np.argmax(pr)))
            done = term or trunc
        ep += 1
    X = np.asarray(X[:a.n_states], dtype=np.float32)
    P = expert_probs(model, norm, X).astype(np.float32)

    q = np.arange(1, a.k + 1) / (a.k + 1)  # k ic yuzdelik
    T = np.stack([np.quantile(X[:, d], q) for d in range(X.shape[1])]).astype(np.float32)

    os.makedirs("data/states", exist_ok=True)
    np.savez_compressed(f"data/states/{name}_expert_s{a.seed}.npz", X=X, P=P, episodes=ep)
    with open(f"data/thresholds_{name}_k{a.k}.json", "w") as f:
        json.dump({"task": a.task, "obs_dim": int(X.shape[1]), "thresholds_per_dim": a.k,
                   "thresholds": T.tolist(), "source": f"usta s{a.seed}, {len(X)} durum, {ep} bolum, tohum 0-{ep - 1}"},
                  f, indent=1)

    bits = encode(X, T)
    print(f"{a.task}: {len(X)} durum, {ep} bolum, {bits.shape[1]} bit")
    for d in range(X.shape[1]):
        uniq = len(np.unique(T[d]))
        const = int((bits[:, d * a.k:(d + 1) * a.k].std(0) == 0).sum())
        print(f"  boyut {d}: aralik [{X[:, d].min():.3f}, {X[:, d].max():.3f}], "
              f"farkli esik {uniq}/{a.k}, sabit bit {const}")
    print(f"  ustanin eylem dagilimi: {np.bincount(P.argmax(1), minlength=P.shape[1]) / len(P)}")


if __name__ == "__main__":
    main()
