"""sw/pb_arm.c'nin bilgisayar denetimi (kart kosusundan once): iki derleme, ikisi de -DPB_HOST (sure olcumu yok).
1. x86 gcc -O2 -ffp-contract=off -DPB_NO_NEON: Python'la ayni libm (bu makinenin glibc'si); fizik 500/500 birebir,
   kapali dongude her politikada 100/100 bolum odulu, son durum ve (ana agda) eylem dizisi birebir olmali. Bu, C fizik
   ve odul kodunun islem sirasinin Python'la ayni oldugunu gosterir.
2. arm-linux-gnueabihf-gcc kartla ayni bayraklar (-O2 -marm -mcpu=cortex-a9 -mfpu=vfpv3 -mfloat-abi=hard, NEON yalnizca
   #pragma'li dosyalarda), -static, qemu-arm -cpu cortex-a9: skaler ve NEON dogrulugu birebir. Kapali dongu birebir
   BEKLENMEZ: ARM glibc'nin sin/cos'u x86 glibc'nin FMA'li surumunden seyrek olarak son bitte farkli (tek adim denetimi
   500/500 tutsa da bolum basina ~30.000 libm cagrisi var) ve salinim kaotik. Olcut: her politikada basari 100 bolumun
   en az 95'inde Python'la ayni, ortalama odul %1 icinde; NEON kapali dongusu skalerle her bolumde birebir ayni.
Kartta (newlib) da ayni durum beklenir.
Kullanim: python gen/check_pb_arm.py [--out gen/out/pbg]  (once python gen/gen_pb_kart.py [ayni --out])"""
import argparse, glob, os, re, subprocess, sys, tempfile

OUT = "gen/out/pb"
INC = []
ARM = ["-O2", "-marm", "-mcpu=cortex-a9", "-mfpu=vfpv3", "-mfloat-abi=hard"]
UYARI = ["-Wall", "-Wextra", "-Wno-unused-function"]


def derle(cc, bayrak, kaynak, exe):
    r = subprocess.run([cc, *bayrak, *UYARI, *INC, *kaynak, "-o", exe, "-lm"], capture_output=True, text=True)
    if r.returncode or r.stderr.strip():
        print(r.stderr)
        if r.returncode:
            sys.exit(1)


def denetle(ad, out, neon, birebir_bekle):
    ok = True
    if "DOGRULUK KALDI" in out or out.count("-> GECTI") != N_AG:
        print(f"{ad}: dogruluk KALDI"); ok = False
    m = re.search(r"FIZIK: (\d+) RK4 adimindan (\d+) birebir", out)
    # x86 (Python'la ayni glibc) birebir olmali; qemu-arm'da ARM glibc sin/cos son bitte seyrek farkli (%2'ye kadar kabul)
    fiz = m and (m.group(1) == m.group(2) or (not birebir_bekle and int(m.group(2)) >= 0.98 * int(m.group(1))))
    print(f"{ad}: fizik {m.group(2)}/{m.group(1)} birebir")
    hil = [l.split(",") for l in out.splitlines() if l.startswith("HIL,") and not l.startswith("HIL,pol")]
    for h in hil:
        birebir = h[5] == "100" and h[6] == "100" and (len(h) < 12 or h[11] == "100")
        yakin = int(h[9]) >= 95 and abs(float(h[3]) - float(h[4])) <= 0.01 * abs(float(h[4]))
        iyi = birebir if birebir_bekle else yakin
        print(f"{ad}: {h[1]} {h[2]}: ort R {h[3]} (Python {h[4]}), R birebir {h[5]}/100, son durum {h[6]}/100, basari "
              f"{h[7]} (Python {h[8]}, ayni {h[9]}/100)" + (f", eylem dizisi birebir {h[11]}/100, ilk fark adimi {h[12]}"
              if len(h) > 12 else "") + (" -> tamam" if iyi else " -> KALDI"))
        ok &= iyi
    if neon:
        b = [l.split(",") for l in out.splitlines() if l.startswith("BOLUM,") and not l.startswith("BOLUM,pol")]
        sk = [r[4] for r in b if r[2] == "skaler"]
        nn = [r[4] for r in b if r[2] == "neon"]
        print(f"{ad}: NEON kapali dongusu skalerle {sum(x == y for x, y in zip(sk, nn))}/{len(sk)} bolumde ayni")
        ok &= sk == nn and len(sk) == 100
    ok &= bool(fiz) and len(hil) == (N_POL + 1 if neon else N_POL) and "PB_ARM BITTI" in out
    return ok


def main():
    global OUT, N_AG, N_POL
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=OUT)
    OUT = ap.parse_args().out
    INC.extend(["-I", "sw", "-I", OUT, "-I", f"{OUT}/klasik", "-I", f"{OUT}/neon"])
    d = tempfile.mkdtemp()
    kl = sorted(glob.glob(f"{OUT}/klasik/*_klasik.c"))
    ne = sorted(glob.glob(f"{OUT}/neon/k*_neon.c"))
    N_AG = len(kl)
    N_POL = int(re.search(r"#define PB_N_POL (\d+)", open(f"{OUT}/pb_data.h").read()).group(1))
    assert N_AG == len(ne) and N_AG > 0, (len(kl), len(ne))
    x86 = os.path.join(d, "pb_x86")
    derle("gcc", ["-O2", "-ffp-contract=off", "-DPB_HOST", "-DPB_NO_NEON"], ["sw/pb_arm.c", *kl], x86)
    o1 = subprocess.run([x86], capture_output=True, text=True).stdout.replace("\r", "")
    ok1 = denetle("x86 glibc", o1, False, True)
    arm = os.path.join(d, "pb_arm")
    derle("arm-linux-gnueabihf-gcc", [*ARM, "-DPB_HOST", "-static"], ["sw/pb_arm.c", *kl, *ne], arm)
    o2 = subprocess.run(["qemu-arm", "-cpu", "cortex-a9", arm], capture_output=True, text=True).stdout.replace("\r", "")
    ok2 = denetle("qemu-arm glibc", o2, True, False)
    open(os.path.join(d, "x86.txt"), "w").write(o1)
    open(os.path.join(d, "arm.txt"), "w").write(o2)
    print(f"ciktilar: {d}")
    print(f"SONUC: {'GECTI' if ok1 and ok2 else 'KALDI'}")
    sys.exit(0 if ok1 and ok2 else 1)


if __name__ == "__main__":
    main()
