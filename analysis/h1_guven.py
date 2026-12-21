"""H1 tablolari icin guven araliklari: 5 tohumlu her kapi agi ayari (gorev, katman x genislik, K, tau, egitim cesidi).
Iki aralik verilir (ikisi de yuzdelik bootstrap, %95, 20000 tekrar, rng tohumu 0):
  tohum:      5 tohumun test_norm degerleri yerine koyarak yeniden orneklenir (yalnizca tohumlar arasi degiskenlik).
  iki duzey:  tohumlar yeniden orneklenir; secilen her tohumun ortalamasina bolum gurultusu eklenir,
              N(0, se), se = test_R_std / sqrt(100) / (R_usta - R_rastgele). Bolum basina odul kaydedilmedigi icin
              ikinci duzey parametriktir.
Not: 5 tohumla yuzdelik bootstrap araligi gercek kapsamdan dar olabilir; "secildi" = tau secim kumesiyle secilmis ayar.
Kullanim: python analysis/h1_guven.py > docs/h1_guven.md"""
import collections, glob, json, re, subprocess, sys
import numpy as np

B, RNG = 20000, np.random.default_rng(0)
ADLAR = {"CartPole-v1": "CartPole", "Acrobot-v1": "Acrobot", "LunarLander-v3": "LunarLander"}


def secilenler():
    """tau secim kumesiyle secilmis ayarlar: train/tau_sec.py (2 katman, K=16) ve tau_secimi_*.txt dosyalari."""
    s = set()
    out = subprocess.run([sys.executable, "train/tau_sec.py", "--liste"], capture_output=True, text=True).stdout
    for line in out.splitlines():
        task, _, w, t = line.split()
        s.add((task, 2, int(w), 16, float(t), ""))
    for f in glob.glob("results/tau_secimi_*.txt"):
        for line in open(f):
            p = line.split()
            if f.endswith("k_tarama.txt") and len(p) == 4:      # ad K genislik tau
                task = {"cartpole": "CartPole-v1", "acrobot": "Acrobot-v1", "lunarlander": "LunarLander-v3"}[p[0]]
                s.add((task, 2, int(p[2]), int(p[1]), float(p[3]), ""))
            elif len(p) == 3:                                    # katman genislik tau (LunarLander)
                s.add(("LunarLander-v3", int(p[0]), int(p[1]), 16, float(p[2]), ""))
    return s


def cesit_secilenler():
    """train/kuyruk.sh 2. adim: secim kumesiyle secilen egitim cesidi (katman genislik tau cesit; '-' = varsayilan)."""
    s = set()
    for f in glob.glob("results/cesit_secimi_*.txt"):
        for line in open(f):
            L, w, t, c = line.split()
            s.add(("LunarLander-v3", int(L), int(w), 16, float(t), "" if c == "-" else c))
    return s


def main():
    ref = {}
    for t, n in [("CartPole-v1", "cartpole"), ("Acrobot-v1", "acrobot"), ("LunarLander-v3", "lunarlander")]:
        e = json.load(open(f"results/expert_{n}_s0.json"))
        ref[t] = e["R_usta"] - e["R_rastgele"]
    g = collections.defaultdict(dict)
    for f in glob.glob("results/pilot_*_G-*.json"):
        d = json.load(open(f))
        m = re.fullmatch(r"G-(\d+)x(\d+)_k(\d+)_tau([\d.]+)_s(\d+)(_.*)?", d["net_id"])
        if not m:
            continue
        key = (d["task"], int(m[1]), int(m[2]), int(m[3]), float(m[4]), m[6] or "")
        g[key][int(m[5])] = (d["test_norm"], d["test_R_std"] / 10.0 / ref[d["task"]])
    sec, csec = secilenler(), cesit_secilenler()
    print("# H1 güven aralıkları (otomatik: analysis/h1_guven.py)\n")
    print("5 tohumlu her ayar. Aralıklar %95 yüzdelik bootstrap (20000 tekrar). 'tohum': yalnızca tohumlar arası;")
    print("'iki düzey': tohumlar + bölüm gürültüsü (test_R_std / 10). 5 tohumla aralık gerçekte biraz daha geniş olabilir.")
    print("✓ = tau yalnızca seçim kümesiyle seçilmiş ayar (varsayılan eğitim); diğerleri tarama satırı.")
    print("çeşit ✓ = öğrenme oranı / adım çeşitleri arasından seçim kümesiyle seçilen (train/kuyruk.sh 2. adım).\n")
    for task in ADLAR:
        rows = [(k, v) for k, v in g.items() if k[0] == task and sorted(v) == [0, 1, 2, 3, 4]]
        if not rows:
            continue
        print(f"## {ADLAR[task]}\n")
        print("| ağ | K | tau | çeşit | seçildi | test ort | tohum %95 | iki düzey %95 | min | 0.90'ı geçen |")
        print("|---|---|---|---|---|---|---|---|---|---|")
        for k, v in sorted(rows, key=lambda r: (r[0][3], r[0][1], r[0][2], r[0][4], r[0][5])):
            x = np.array([v[s][0] for s in range(5)])
            se = np.array([v[s][1] for s in range(5)])
            idx = RNG.integers(0, 5, (B, 5))
            m1 = x[idx].mean(1)
            m2 = (x[idx] + RNG.standard_normal((B, 5)) * se[idx]).mean(1)
            lo1, hi1 = np.percentile(m1, [2.5, 97.5])
            lo2, hi2 = np.percentile(m2, [2.5, 97.5])
            print(f"| {k[1]}x{k[2]} | {k[3]} | {k[4]:g} | {k[5].lstrip('_') or '-'} | {' '.join(x for x in ('✓' if k in sec else '', 'çeşit ✓' if k in csec else '') if x)} | "
                  f"{x.mean():.3f} | {lo1:.3f}-{hi1:.3f} | {lo2:.3f}-{hi2:.3f} | {x.min():.3f} | {(x >= .9).sum()}/5 |")
        print()


if __name__ == "__main__":
    main()
