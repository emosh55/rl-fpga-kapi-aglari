"""Demo kart kaydini bilgisayar kosulariyla ve bulutun 16 olcumlu beklentisiyle karsilastirir.
  python analysis/pb_demo_karsilastir.py results/pbdemo_2026-11-30.txt
1. Ayni C (sw/pb_demo.c) x86 glibc'de (skaler karar) ve qemu-arm'da (ARM glibc, gercek NEON): son durum bit bit ayni
   mi, basari ayni mi, ilk farkli kare (kart newlib libm kullanir; sin/cos/atan/exp'in son biti farkli olabilir).
2. Bulut beklentisi (gen/out/pbdemo/senaryolar.json bek_sol/bek_sag = 16 olcumde basari): kesin (16/16 ya da 0/16)
   senaryolarda kartin uyumu; toplam basari icin beklenen deger ve Bernoulli std'si (z).
Cikti: results/pbdemo_karsilastirma.txt"""
import glob, json, os, subprocess, sys, tempfile
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "gen"))
import pb_demo_oku as oku

INC = ["-I", "sw", "-I", "gen/out/pbdemo", "-I", "gen/out/pbk_pb_6432_v", "-I", "gen/out/pbg/klasik", "-I",
       "gen/out/pbg/neon"]
ARM = ["-O2", "-marm", "-mcpu=cortex-a9", "-mfpu=vfpv3", "-mfloat-abi=hard"]


def kosu(cc, bayrak, kaynak, calistir, d, ad):
    exe = os.path.join(d, ad)
    subprocess.run([cc, *bayrak, *INC, *kaynak, "-o", exe, "-lm"], check=True, capture_output=True)
    return oku.oku(subprocess.run([*calistir, exe], capture_output=True, text=True, check=True).stdout)


def karsilastir(A, B, ns, nkare):
    xf = bas = 0
    ilk = []
    for k in A["kosu"]:
        a, b = A["kosu"][k], B["kosu"][k]
        xf += np.array_equal(a["xf"].view(np.uint64), b["xf"].view(np.uint64))
        bas += a["basari"] == b["basari"]
        fark = np.nonzero(np.any(a["kod"] != b["kod"], axis=1))[0]
        ilk.append(int(fark[0]) if len(fark) else nkare)
    ilk = np.array(ilk)
    return xf, bas, ilk


def main():
    kayit = sys.argv[1]
    os.chdir(KOK)
    K = oku.oku(open(kayit, encoding="utf-8", errors="replace").read())
    assert not K["hatalar"], K["hatalar"][:5]
    ns, ni, nk, kare_s = K["ns"], K["n_itme"], K["nkare"], K["kayit"] * 0.002
    S = json.load(open("gen/out/pbdemo/senaryolar.json"))
    KL = sorted(glob.glob("gen/out/pbg/klasik/*_klasik.c"))
    NE = sorted(glob.glob("gen/out/pbg/neon/k*_neon.c"))
    d = tempfile.mkdtemp()
    X = kosu("gcc", ["-O2", "-ffp-contract=off", "-std=gnu11", "-DPBD_HOST"], ["sw/pb_demo.c", *KL], [], d, "x86")
    Q = kosu("arm-linux-gnueabihf-gcc", [*ARM, "-std=gnu11", "-DPBD_HOST", "-DPBD_NEON", "-static"],
             ["sw/pb_demo.c", *KL, *NE], ["qemu-arm", "-cpu", "cortex-a9"], d, "arm")
    M = [f"Demo kart kaydi {os.path.basename(kayit)} ({2 * ns} kosu, {nk} kare, kare {kare_s * 1000:.0f} ms) "
         f"karsilastirmasi (analysis/pb_demo_karsilastir.py)", ""]
    M.append("1. Ayni C programi baska libm ile (kart: newlib; x86 ve qemu-arm: glibc)")
    for ad, R in (("x86 glibc, skaler karar", X), ("qemu-arm glibc, NEON karar", Q)):
        xf, bas, ilk = karsilastir(K, R, ns, nk)
        ayr = ilk[ilk < nk]
        M.append(f"   kart vs {ad}: son durum bit bit ayni {xf}/{2 * ns}, basari ayni {bas}/{2 * ns}; "
                 f"kare kodlari tamamen ayni {np.sum(ilk == nk)}/{2 * ns}; ayrisan kosularda ilk farkli kare medyan "
                 f"{np.median(ayr) * kare_s:.2f} s (en erken {ayr.min() * kare_s:.2f} s)" if len(ayr) else
                 f"   kart vs {ad}: son durum bit bit ayni {xf}/{2 * ns}, basari ayni {bas}/{2 * ns}; kodlar hep ayni")
    xf, bas, _ = karsilastir(X, Q, ns, nk)
    M.append(f"   (x86 vs qemu-arm: son durum ayni {xf}/{2 * ns}, basari ayni {bas}/{2 * ns})")
    M += ["", "2. Bulutun 16 olcumlu beklentisiyle (m1 x (1 + j 1e-12), j 0..7 x iki ters matris yolu)"]
    for kume, ara in (("itme", range(0, ni)), ("model", range(ni, ns))):
        for pol, ad in ((0, "64 NEON"), (1, "64x32 FPGA")):
            bek = np.array([S[e]["bek_sol" if pol == 0 else "bek_sag"] for e in ara]) / 16.0
            b = np.array([K["kosu"][(e, pol)]["basari"] for e in ara])
            kes1, kes0 = bek == 1.0, bek == 0.0
            sd = np.sqrt(np.sum(bek * (1 - bek)))
            M.append(f"   {kume:<5} {ad:<10}: kart {b.sum():3d}/{len(b)}, beklenen {bek.sum():6.1f} +- {sd:4.1f} "
                     f"(z {(b.sum() - bek.sum()) / sd:+.2f}); kesin basarili {kes1.sum()} senaryonun {b[kes1].sum()}'i "
                     f"kartta basarili, kesin basarisiz {kes0.sum()} senaryonun {(1 - b[kes0]).sum()}'i kartta basarisiz; "
                     f"belirsiz {np.sum(~kes1 & ~kes0)}")
        b0 = np.array([K["kosu"][(e, 0)]["basari"] for e in ara])
        b1 = np.array([K["kosu"][(e, 1)]["basari"] for e in ara])
        M.append(f"   {kume:<5} kartta: yalniz 64x32 ayakta {np.sum(b1 & ~b0.astype(bool))}, yalniz 64 ayakta "
                 f"{np.sum(b0 & ~b1.astype(bool))}, ikisi {np.sum(b0 & b1)}, hicbiri {np.sum((1 - b0) & (1 - b1))}")
    metin = "\n".join(M)
    print(metin)
    open("results/pbdemo_karsilastirma.txt", "w").write(metin + "\n")


if __name__ == "__main__":
    main()
