"""Pendubot gurbuz egitim 500 Hz ozeti: 100 Hz'de egitilen gurbuz aglar (pendubot_t6r) ile 500 Hz'de egitilenler
(pendubot_t6r5) yarisma dayaniklilik testinde (train/pendubot_saglam.py), 100 ve 500 Hz'de yan yana.
Okur: results/pendubot_saglam_t6r/*.json, results/pendubot_saglam_t6r5/*.json, results/klasik_pendubot_t6r5_*.json,
results/expert_pendubot_t6r5_s0.json. Yazar: results/pendubot_500_ozet.txt.
On tahmin: docs/pendubot_500_tahmin.md (1. deneme), docs/pendubot_500b_tahmin.md (2. deneme)."""
import glob, json, os
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OLCUTLER = ["model", "olcum_gurultusu", "tork_gurultusu", "tork_tepkisi", "gecikme", "darbe"]
AGLAR = ["usta", "K-64_b8_m", "K-64x32_b8_m", "K-64x64_b8_m", "K-64_b0"]
ON = [("pendubot_t6r", "100 Hz"), ("pendubot_t6r5", "500 Hz")]


def oku(on):
    ek = "_" + on.split("_", 1)[1]
    out = {}
    for f in glob.glob(os.path.join(KOK, "results", "pendubot_saglam" + ek, "*hz.json")):
        d = json.load(open(f))
        ad = "usta" if d["ag"] == "usta" else d["ag"].rsplit("_s", 1)[0]
        out.setdefault((ad, d["hz"]), []).append(d)
    return out


def main():
    y = ["Pendubot gurbuz egitim: 100 Hz'de egitilen (pendubot_t6r) ile 500 Hz'de egitilen (pendubot_t6r5) aglar",
         "Yarisma dayaniklilik testi (train/pendubot_saglam.py), genel = 6 olcut ortalamasi; ogrenciler tohum ortalamasi,",
         "usta tek; nominal = bozulmasiz x0 = 0 bolumu basarili olan tohum sayisi", ""]
    R = {on: oku(on) for on, _ in ON}
    for hz in (100, 500):
        y.append(f"Test hizi {hz} Hz")
        y.append(f"{'ag':<14} {'egitim':>7} {'n':>2} {'nominal':>8} " + " ".join(f"{o[:9]:>9}" for o in OLCUTLER)
                 + f" {'genel':>7} {'min':>6}")
        for ad in AGLAR:
            for on, et in ON:
                v = R[on].get((ad, hz))
                if not v:
                    continue
                gen = [d["puan"]["genel"] for d in v]
                y.append(f"{ad:<14} {et:>7} {len(v):>2} {sum(d['nominal_basari'] for d in v):>5}/{len(v):<2} "
                         + " ".join(f"{np.mean([d['puan'][o] for d in v]):9.3f}" for o in OLCUTLER)
                         + f" {np.mean(gen):7.3f} {min(gen):6.3f}")
        y.append("")
    y.append("Ogrenciler, 500 Hz bozulmali ortamda test puani (100 test tohumu, 500 Hz gurbuz ustaya gore normalize)")
    for ad in AGLAR[1:]:
        v = [json.load(open(f)) for f in sorted(glob.glob(os.path.join(KOK, "results", f"klasik_pendubot_t6r5_{ad}_s*.json")))]
        if v:
            t = [d["test_norm"] for d in v]
            y.append(f"  {ad:<14} {np.mean(t):.3f} (en kotu {min(t):.3f}), 0.90 gecen {sum(d['esik_090_gecti'] for d in v)}/{len(v)}, "
                     f"egitim {np.mean([d['sure_dk'] for d in v]):.1f} dk")
    f = os.path.join(KOK, "results", "expert_pendubot_t6r5_s0.json")
    if os.path.exists(f):
        d = json.load(open(f))
        y.append(f"500 Hz gurbuz usta: R {d['R_usta']:.1f} (rastgele {d['R_rastgele']:.1f}; odul x 1/5, 100 Hz ile ayni olcek), "
                 f"{d['sure_dk']} dk")
        if d.get("secilen"):
            y.append(f"  secilen ogrenme hizi {d['secilen']}, dogrulama en iyi {d['dogrulama_en_iyi']:.1f} (adim "
                     f"{d['en_iyi_adim']}; adim 0 = 100 Hz usta), ayrinti results/pendubot_500_secim.txt")
    s = "\n".join(y) + "\n"
    open(os.path.join(KOK, "results", "pendubot_500_ozet.txt"), "w").write(s)
    print(s)


if __name__ == "__main__":
    main()
