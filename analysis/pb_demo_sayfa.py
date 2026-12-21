"""Demo sayfasinin verisi: sw/pb_demo.c ciktisi (kart kaydi) -> demo/pendubot/veri.json.
  python analysis/pb_demo_sayfa.py results/pbdemo_2026-11-29.txt            # kart kaydi
  python analysis/pb_demo_sayfa.py /tmp/x86.txt --kaynak bilgisayar         # deneme (sayfa bunu ust bantta yazar)
veri.json: meta (kaynak, senaryo sayilari, karar sureleri, capraz, ozet), senaryo [{tur, ad, itme [t_p, sigma, A],
bek [sol, sag] (bulut, 16 olcumde basari)}], kosu [[sol, sag] her senaryo icin: {b: basari, k: 251 kare x 2 aci,
3 onaltilik hane (12 bit, 4096 = 2 pi)}]. Okuyucu gen/pb_demo_oku.py (checksum'lu)."""
import argparse, json, os, sys

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "gen"))
import pb_demo_oku as oku


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("kayit")
    ap.add_argument("--kaynak", default="kart", choices=["kart", "bilgisayar"])
    ap.add_argument("--cikti", default=os.path.join(KOK, "demo", "pendubot", "veri.json"))
    a = ap.parse_args()
    R = oku.oku(open(a.kayit, encoding="utf-8", errors="replace").read())
    if R["hatalar"]:
        print("\n".join(R["hatalar"][:20]))
        sys.exit(f"{len(R['hatalar'])} hata: kayit eksik ya da bozuk")
    S = json.load(open(os.path.join(KOK, "gen", "out", "pbdemo", "senaryolar.json")))
    assert len(S) == R["ns"], (len(S), R["ns"])
    kosu = []
    for e in range(R["ns"]):
        ikili = []
        for pol in (0, 1):
            r = R["kosu"][(e, pol)]
            ikili.append(dict(b=r["basari"], k="".join(f"{v:03X}" for v in r["kod"].reshape(-1))))
        kosu.append(ikili)
    ozet = {z[1]: z[2:] for z in R["ozet"]}
    n_i = R["n_itme"]
    meta = dict(kaynak=a.kaynak, ns=R["ns"], n_itme=n_i, nkare=R["nkare"], kare_s=R["kayit"] * 0.002,
                l1=0.2, l2=0.3, sure_ns=R["csv"], ozet=ozet,
                basari=dict(itme=[sum(kosu[e][p]["b"] for e in range(n_i)) for p in (0, 1)],
                            model=[sum(kosu[e][p]["b"] for e in range(n_i, R["ns"])) for p in (0, 1)]),
                capraz=sum(r["capraz"] for r in R["kosu"].values()))
    os.makedirs(os.path.dirname(a.cikti), exist_ok=True)
    with open(a.cikti, "w") as f:
        json.dump(dict(meta=meta, senaryo=[dict(tur=s["tur"], ad=s["ad"], itme=s["itme"], bek=[s["bek_sol"], s["bek_sag"]])
                                           for s in S], kosu=kosu), f, ensure_ascii=False, separators=(",", ":"))
    print(f"{a.cikti}: {os.path.getsize(a.cikti) / 1e6:.2f} MB; kaynak {a.kaynak}; basari itme {meta['basari']['itme']}, "
          f"model {meta['basari']['model']}; capraz {meta['capraz']}; sureler {R['csv']}")


if __name__ == "__main__":
    main()
