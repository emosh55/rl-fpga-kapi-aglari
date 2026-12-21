"""tau secimi (analiz dokumani 4.3): her (gorev, genislik) icin tohum 0-2'nin SECIM kumesi puanina gore en iyi tau.
Secim puani = pilot.py'nin sectigi turun secim_ayrik_norm degeri (tohumlar 10000-10099). Test kumesi (20000-20099)
secimde HIC kullanilmaz; test puanlari yalnizca tabloda raporlanir.
Kullanim: python train/tau_sec.py            -> tablo
          python train/tau_sec.py --liste    -> secilen tau'lar, satir basina "Gorev-v1 gorev genislik tau" (betik okur)"""
import collections, glob, json, re, sys

import numpy as np

KUCUK = {"CartPole-v1": (32, 64, 128, 512, 1024), "Acrobot-v1": (48, 64, 128, 512, 1024),
         "LunarLander-v3": (64, 128, 256, 512, 1024)}   # tau taramasi yapilan boyutlar


def topla():
    r = collections.defaultdict(dict)
    for f in glob.glob("results/pilot_*_G-2x*_k16_tau*_s*.json"):
        d = json.load(open(f))
        m = re.fullmatch(r"G-2x(\d+)_k16_tau([\d.]+)_s(\d+)", d["net_id"])
        if not m:
            continue
        sel = max(t["secim_ayrik_norm"] for t in d["turlar"])
        r[(d["task"], int(m[1]), float(m[2]))][int(m[3])] = (sel, d["test_norm"])
    return r


def sec(r):
    out = {}
    for task, widths in KUCUK.items():
        for w in widths:
            aday = [(np.mean([r[k][s][0] for s in (0, 1, 2)]), k[2]) for k in r
                    if k[0] == task and k[1] == w and all(s in r[k] for s in (0, 1, 2))]
            if aday:
                out[(task, w)] = max(aday)[1]
    return out


def main():
    r = topla()
    secim = sec(r)
    if "--liste" in sys.argv:
        for (task, w), tau in sorted(secim.items()):
            print(task, task.split("-")[0].lower(), w, f"{tau:g}")
        return
    print("gorev     boyut  tau  secim(s0-2)  tohum  test ort   std    min   0.90'i gecen  secildi")
    for k in sorted(r):
        task, w, tau = k
        s = r[k]
        sel = np.mean([s[i][0] for i in (0, 1, 2) if i in s])
        te = np.array([v[1] for v in s.values()])
        mark = "  <==" if secim.get((task, w)) == tau else ""
        print(f"{task.split('-')[0]:9s} 2x{w:<5d}{tau:4g}   {sel:.4f}      {len(s)}    {te.mean():.4f}  {te.std(ddof=1) if len(te) > 1 else 0:.4f}"
              f"  {te.min():.4f}   {int((te >= 0.90).sum())}/{len(te)}{mark}")


if __name__ == "__main__":
    main()
