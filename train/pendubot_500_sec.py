"""Pendubot 500 Hz gurbuz usta, 2. deneme: paralel egitilen ogrenme hizi varyantlarindan (train/pendubot_500.sh, A adimi)
birini DOGRULAMA puanina gore secer. Dogrulama tohumlari 30000-30019; test tohumlari (20000-20099) ve yarisma
dayaniklilik testi secimde kullanilmaz. Durma kurali tetiklenen varyant elenir.
Secilenin dosyalari ogrencilerin ve testin okudugu adlara kopyalanir: data/experts/ppo_pendubot_t6r5_s0.zip,
data/experts/pendubot_t6r5_s0_vecnormalize.pkl, results/expert_pendubot_t6r5_s0.json (+ "secilen", "varyantlar").
Hepsi durduysa yalnizca json yazilir, "durdu": true. Ozet: results/pendubot_500_secim.txt.
Kullanim: python train/pendubot_500_sec.py 1e-4 3e-4   (on tahmin: docs/pendubot_500b_tahmin.md)"""
import json, os, shutil, sys

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")


def yol(*p):
    return os.path.join(KOK, *p)


def main():
    lrs = sys.argv[1:]
    assert lrs, "ogrenme hizi varyantlari verilmedi"
    V = {lr: json.load(open(yol("results", f"expert_pendubot_t6r5_lr{lr}_s0.json"))) for lr in lrs}
    y = ["Pendubot 500 Hz gurbuz usta, 2. deneme: ogrenme hizi varyantlari (dogrulama = belirlenimci politika,",
         "20 bozulmali bolum, tohum 30000-30019; secim test tohumlarini kullanmaz)"]
    for lr, d in V.items():
        dg = d["dogrulama"]
        y.append(f"  lr {lr}: durdu {d['durdu']}, dogrulama baslangic {dg[0][1]:.1f}, son {dg[-1][1]:.1f}, en iyi "
                 f"{d['dogrulama_en_iyi']:.1f} (adim {d['en_iyi_adim']}), {d['sure_dk']} dk")
        y.append("     " + " ".join(f"{n / 1e6:g}M:{r:.0f}" for n, r in dg))
    aday = {lr: d for lr, d in V.items() if not d["durdu"]}
    ozet = {lr: {k: d[k] for k in ("durdu", "dogrulama", "dogrulama_en_iyi", "en_iyi_adim", "R_usta", "sure_dk")}
            for lr, d in V.items()}
    if not aday:
        out = {"task": "PendubotT6R5-v0", "seed": 0, "deneme": 2, "durdu": True, "secilen": None, "varyantlar": ozet}
        y.append("SECIM: butun varyantlarda durma kurali tetiklendi; usta yok, ogrenci egitilmez.")
    else:
        lr = max(aday, key=lambda k: aday[k]["dogrulama_en_iyi"])
        for kaynak, hedef in ((f"ppo_pendubot_t6r5_lr{lr}_s0.zip", "ppo_pendubot_t6r5_s0.zip"),
                              (f"pendubot_t6r5_lr{lr}_s0_vecnormalize.pkl", "pendubot_t6r5_s0_vecnormalize.pkl")):
            shutil.copyfile(yol("data", "experts", kaynak), yol("data", "experts", hedef))
        out = dict(aday[lr], secilen=lr, varyantlar=ozet)
        y.append(f"SECIM: lr {lr} (dogrulama en iyi {aday[lr]['dogrulama_en_iyi']:.1f}, adim {aday[lr]['en_iyi_adim']})"
                 + ("; en iyi agirliklar 100 Hz usta ile ayni (adim 0): 500 Hz egitimi dogrulamada iyilestirmedi"
                    if aday[lr]["en_iyi_adim"] == 0 else ""))
    json.dump(out, open(yol("results", "expert_pendubot_t6r5_s0.json"), "w"), indent=2)
    s = "\n".join(y) + "\n"
    open(yol("results", "pendubot_500_secim.txt"), "w").write(s)
    print(s, end="")


if __name__ == "__main__":
    main()
