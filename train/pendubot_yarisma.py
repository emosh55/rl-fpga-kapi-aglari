"""Pendubot: ogrencileri ve ustayi YARISMA SIMULATORU AYARLARIYLA yeniden oynatir (kaynak denetimi).
Bizim ortam (train/pendubot.py) ile RealAIGym yarisma simulasyonu (double_pendulum 1e8544e,
leaderboard/pendubot/simulation_v2/sim_parameters.py) arasinda kalan iki fark:
  1. entegrasyon: biz RK4 dt 0.01; yarisma RK4 dt 0.002.  Burada: kontrol 100 Hz (eylem 0.01 s tutulur),
     fizik 5 x RK4 dt 0.002 alt adim.
  2. baslangic: biz U(-0.05, 0.05); yarisma tam x0 = [0, 0, 0, 0].
Tork siniri, parametreler, surtunme (0), motor ataleti (0) ve sure (10 s) zaten ayni.
Uc oynatma, ayni 20 test tohumu (20000-20019):
  (a) bizim ortam                         -> kayitli sonucla ayni olmali (ag ileri yolu dogru mu?)
  (b) yarisma: 5 x 0.002 alt adim, ayni baslangiclar
  (c) yarisma: 5 x 0.002 alt adim, x0 = 0 (tek bolum)
Basari iki olcutle: bizimki (son 2 s tepede) ve yarismaninki (pendubot.basari_yarisma).
Kullanim: python train/pendubot_yarisma.py Pendubot-v0 [PendubotT6-v0 ...]  -> results/<ad>_yarisma.txt"""
import glob, json, re, sys
from multiprocessing import Pool
import numpy as np
sys.path.insert(0, "train")
import pendubot as pb
from collect_thresholds import NAMES

TOHUM = list(range(20000, 20020))


def tur(t):  # "ap_fixed<8,3>" -> (8, 3)
    a, b = t[t.index("<") + 1:-1].split(",")
    return int(a), int(b)


def politika(d):
    """data/klasik JSON -> gozlem -> eylem. train/klasik.py ile ayni kurallar (AP_RND, AP_SAT, argmax en kucuk indeks)."""
    mu, sd = np.float32(d["input"]["mu"]), np.float32(d["input"]["std"])
    gir = None if d["input"]["type"] == "float" else tur(d["input"]["type"])
    L = []
    for k in d["layers"]:
        a = tur(k["a_type"]) if k["relu"] and "a_type" in k else None
        L.append((np.asarray(k["W"], np.float64), np.asarray(k["b"], np.float64), k["relu"], a))

    def f(o):
        x = ((np.asarray(o, np.float32) - mu) / sd).astype(np.float64)
        if gir:
            W, I = gir
            x = np.clip(np.floor(x * 2.0 ** (W - I) + 0.5), -2 ** (W - 1), 2 ** (W - 1) - 1) / 2.0 ** (W - I)
        for W_, b_, relu, a in L:
            x = W_ @ x + b_
            if relu:
                x = np.maximum(x, 0)
                if a:
                    x = np.minimum(np.floor(x * 2.0 ** (a[0] - a[1]) + 0.5), 2 ** a[0] - 1) / 2.0 ** (a[0] - a[1])
        return int(np.argmax(x))
    return f


def oyna(pol, s, tmax, alt):
    R, h = 0.0, []
    for _ in range(pb.T_MAX):
        u = tmax * (pol(pb.obs_of(s)) - 4) / 4.0
        for _ in range(alt):
            s = pb.step_state(s, u, pb.P, pb.DT / alt)
        R += pb.odul(s)
        h.append(pb.yukseklik(s, pb.P))
    ok_y, i = pb.basari_yarisma(h)
    return R, bool((np.array(h[-200:]) >= 0.9 * (pb.P["l1"] + pb.P["l2"])).all()), ok_y, i * pb.DT


def baslangiclar(tmax):
    env = pb.Pendubot(tmax=tmax)
    out = []
    for s in TOHUM:
        env.reset(seed=s)
        out.append(env.state)
    return out


def degerlendir(is_):
    ad, pol_kaynak, tmax, kayitli = is_
    pol = politika(json.load(open(pol_kaynak))) if isinstance(pol_kaynak, str) else pol_kaynak
    b0 = baslangiclar(tmax)
    a = [oyna(pol, s, tmax, 1) for s in b0]
    b = [oyna(pol, s, tmax, 5) for s in b0]
    c = oyna(pol, (0.0, 0.0, 0.0, 0.0), tmax, 5)
    return ad, kayitli, a, b, c


def main():
    satirlar = []
    for task in sys.argv[1:]:
        name = NAMES[task]
        tmax = pb.Pendubot(**({"tmax": 6.0} if task == "PendubotT6-v0" else {})).tmax
        isler = []
        for f in sorted(glob.glob(f"data/klasik/{name}_K-*.json")):
            nid = json.load(open(f))["net_id"]
            r = f"results/klasik_{name}_{nid}.json"
            kay = json.load(open(r))["test_norm"] if glob.glob(r) else float("nan")
            isler.append((nid, f, tmax, kay))
        with Pool(8) as p:
            sonuc = p.map(degerlendir, isler)
        try:   # usta (PPO + VecNormalize); yalnizca usta dosyalari olan makinede
            from collect_thresholds import load_expert, expert_probs
            model, norm = load_expert(task, 0)
            up = lambda o: int(np.argmax(expert_probs(model, norm, np.asarray(o, np.float32)[None])[0]))
            sonuc.insert(0, degerlendir(("usta", up, tmax, float("nan"))))
        except Exception as e:   # noqa: BLE001
            print(f"usta oynatilamadi: {e}")
        R_usta = json.load(open(f"results/expert_{name}_s0.json"))["R_usta"] if glob.glob(f"results/expert_{name}_s0.json") else None
        satirlar.append(f"\n{task} (tork siniri {tmax:g} Nm), test tohumlari 20000-20019; R ortalamasi, basari bizim / yarisma olcutu")
        satirlar.append("ag               kayitli norm | (a) bizim ortam        | (b) yarisma, ayni baslangic | (c) x0 = 0: R, bizim, yarisma, tepeye varis")
        fark = 0
        for ad, kay, a, b, c in sonuc:
            fa = lambda v: f"R {np.mean([x[0] for x in v]):6.1f} {sum(x[1] for x in v):>2}/20 {sum(x[2] for x in v):>2}/20"
            satirlar.append(f"{ad:<16} {kay:>12.4f} | {fa(a)} | {fa(b)}      | R {c[0]:6.1f} {'E' if c[1] else 'H'} {'E' if c[2] else 'H'} {c[3]:.2f} s")
            fark += sum(x[1] for x in a) != sum(x[1] for x in b)
        satirlar.append(f"(a) ile (b) basari sayisi farkli olan ag: {fark}/{len(sonuc)}" + (f"; usta R (100 tohum) {R_usta:.1f}" if R_usta else ""))
    metin = "\n".join(satirlar)
    print(metin)
    with open("results/pendubot_yarisma.txt", "w") as f:
        f.write("Pendubot ogrencileri yarisma simulatoru ayarlariyla (train/pendubot_yarisma.py)\n" + metin + "\n")


if __name__ == "__main__":
    main()
