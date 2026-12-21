"""sw/pb_demo.c'nin bilgisayar denetimi (kart kosusundan once) ve Vitis paketi.
1. x86 gcc -O2 -ffp-contract=off -DPBD_HOST (FPGA ve NEON yerine skaler C; Python'la ayni glibc): 354 senaryo x 2
   politikanin hepsinde son durum (64 bit) ve 251 karenin 12 bitlik kodlari train/pendubot_demo.benzet_iz(ters="c")
   ile BIT BIT ayni olmali; cikti gen/pb_demo_oku.py ile okunur (kart kaydini da ayni okuyucu okuyacak).
2. arm-linux-gnueabihf-gcc kart bayraklari (-O2 -marm -mcpu=cortex-a9 -mfpu=vfpv3 -mfloat-abi=hard), -DPBD_HOST
   -DPBD_NEON, qemu-arm: gercek NEON kararlari skalerle her adimda ayni (capraz 0). ARM glibc'nin libm'i x86'dan
   son bitte ayrilabildigi icin bolum sonuclari birebir BEKLENMEZ; kac bolumun ayni kaldigi yazilir (kartta newlib
   icin beklenti).
3. Paket: paketler/sw/pbdemo_vitis.zip (duz; Empty Application'in src klasorune).
Kullanim: python gen/check_pb_demo.py [--zip paketler/sw/pbdemo_vitis.zip]"""
import argparse, glob, os, subprocess, sys, tempfile, zipfile
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
sys.path.insert(0, os.path.join(KOK, "train"))
sys.path.insert(0, os.path.join(KOK, "gen"))
import pendubot_saglam as ps
import pendubot_demo as pd
import gen_pb_demo as gpd
import pb_demo_oku as oku

INC = ["-I", "sw", "-I", "gen/out/pbdemo", "-I", "gen/out/pbk_pb_6432_v", "-I", "gen/out/pbg/klasik", "-I",
       "gen/out/pbg/neon"]
UYARI = ["-Wall", "-Wextra", "-Wno-unused-function", "-Wno-unused-const-variable", "-Wno-unused-variable"]
ARM = ["-O2", "-marm", "-mcpu=cortex-a9", "-mfpu=vfpv3", "-mfloat-abi=hard"]
KL = sorted(glob.glob("gen/out/pbg/klasik/*_klasik.c"))
NE = sorted(glob.glob("gen/out/pbg/neon/k*_neon.c"))


def derle(cc, bayrak, kaynak, exe):
    r = subprocess.run([cc, *bayrak, *UYARI, *INC, *kaynak, "-o", exe, "-lm"], capture_output=True, text=True)
    if r.returncode or r.stderr.strip():
        print(r.stderr[-3000:])
        if r.returncode:
            sys.exit(1)
    return not r.stderr.strip()


def python_kosu():
    """Python yansimasi: her senaryo, her politika: (xf (N, 4), kod (N, nkare, 2))."""
    T = gpd.senaryo_tablosu()
    nd = len(np.arange(0, ps.TF, ps.DT))
    P = [t[2] for t in T]
    D = np.stack([pd.itme_dizisi(t[3][0], t[3][2], t[3][1]) if t[3][2] != 0 else np.zeros(nd) for t in T])   # t_p, A, sigma
    out = {}
    for pol, ad in ((0, pd.SOL), (1, pd.SAG)):
        xf, kare, _ = pd.benzet_iz(P, D, ps.politika_yukle(ad, 0, pd.ON), "c", kayit=gpd.KAYIT_KART)
        out[pol] = (xf, np.stack([oku.acikod(kare[..., 0]), oku.acikod(kare[..., 1])], -1))
    return T, out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--zip", default="paketler/sw/pbdemo_vitis.zip")
    a = ap.parse_args()
    os.chdir(KOK)
    d = tempfile.mkdtemp()
    ok = True
    # 1. x86
    x86 = os.path.join(d, "pbd_x86")
    temiz = derle("gcc", ["-O2", "-ffp-contract=off", "-std=gnu11", "-DPBD_HOST"], ["sw/pb_demo.c", *KL], x86)
    o1 = subprocess.run([x86], capture_output=True, text=True).stdout
    open(os.path.join(d, "x86.txt"), "w").write(o1)
    R = oku.oku(o1)
    T, PY = python_kosu()
    n = len(T)
    assert R["ns"] == n and R["nkare"] == PY[0][1].shape[1], (R["ns"], R["nkare"])
    xf_ayni = kod_ayni = bas_ayni = 0
    for pol in (0, 1):
        xf, kod = PY[pol]
        for e in range(n):
            r = R["kosu"].get((e, pol))
            if r is None or r["kod"] is None:
                continue
            xf_ayni += np.array_equal(r["xf"].view(np.uint64), xf[e].view(np.uint64))
            kod_ayni += np.array_equal(r["kod"], kod[e])
            bas_ayni += r["basari"] == int(ps.basari(xf[e:e + 1])[0])
    capraz = sum(r["capraz"] for r in R["kosu"].values())
    print(f"1. x86 glibc: derleme {'uyarisiz' if temiz else 'UYARILI'}; okuyucu hatasi {len(R['hatalar'])}; "
          f"{2 * n} kosuda son durum bit bit {xf_ayni}, 251 kare kodu ayni {kod_ayni}, basari ayni {bas_ayni}; "
          f"capraz {capraz}; {'DOGRULUK GECTI' in o1 and 'PBD BITTI' in o1}")
    ok &= temiz and not R["hatalar"] and xf_ayni == kod_ayni == bas_ayni == 2 * n and capraz == 0 and "PBD BITTI" in o1
    for z in R["ozet"]:
        print("   ", ",".join(z))
    # 2. qemu-arm, gercek NEON
    arm = os.path.join(d, "pbd_arm")
    temiz2 = derle("arm-linux-gnueabihf-gcc", [*ARM, "-std=gnu11", "-DPBD_HOST", "-DPBD_NEON", "-static"],
                   ["sw/pb_demo.c", *KL, *NE], arm)
    o2 = subprocess.run(["qemu-arm", "-cpu", "cortex-a9", arm], capture_output=True, text=True).stdout
    open(os.path.join(d, "arm.txt"), "w").write(o2)
    R2 = oku.oku(o2)
    c0 = sum(r["capraz"] for (e, pol), r in R2["kosu"].items() if pol == 0)
    c1 = sum(r["capraz"] for (e, pol), r in R2["kosu"].items() if pol == 1)
    ay = sum(np.array_equal(R2["kosu"][k]["xf"].view(np.uint64), R["kosu"][k]["xf"].view(np.uint64))
             for k in R2["kosu"] if k in R["kosu"])
    ab = sum(R2["kosu"][k]["basari"] == R["kosu"][k]["basari"] for k in R2["kosu"] if k in R["kosu"])
    print(f"2. qemu-arm (NEON, ARM glibc): derleme {'uyarisiz' if temiz2 else 'UYARILI'}; okuyucu hatasi "
          f"{len(R2['hatalar'])}; capraz NEON 64 {c0}, 64x32 {c1}; x86 ile son durum bit bit {ay}/{2 * n}, basari ayni "
          f"{ab}/{2 * n}")
    for z in R2["ozet"]:
        print("   ", ",".join(z))
    ok &= temiz2 and not R2["hatalar"] and c0 == 0 and "DOGRULUK GECTI" in o2 and "PBD BITTI" in o2
    print(f"ciktilar: {d}")
    # 3. paket
    if ok:
        dosya = ["sw/pb_demo.c", "sw/pb_demo_fizik.h", "gen/out/pbdemo/pb_demo_data.h",
                 "gen/out/pbk_pb_6432_v/pbk_table.h"] + KL + sorted(glob.glob("gen/out/pbg/klasik/*.h")) + \
                sorted(glob.glob("gen/out/pbg/neon/*"))
        assert len(set(map(os.path.basename, dosya))) == len(dosya), "ayni adli iki dosya"
        with zipfile.ZipFile(a.zip, "w", zipfile.ZIP_DEFLATED) as z:
            for f in dosya:
                z.write(f, os.path.basename(f))
        print(f"3. {a.zip}: {len(dosya)} dosya (duz)")
    print(f"SONUC: {'GECTI' if ok else 'KALDI'}")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
