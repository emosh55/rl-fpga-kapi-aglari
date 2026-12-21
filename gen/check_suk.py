"""Swing-up FPGA paketinin bulut denetimi (kart kosusundan once), gen/gen_suk.py'den sonra:
1. iverilog: AXI-Lite kabugu + GERCEK cekirdek (hk_su_16_v.v) 400 altin vektorde (tb_pbk_su_16_v.v) GECTI olmali; sayac.
2. x86 gcc -O2 -ffp-contract=off -DSUK_HOST -DSUK_NO_NEON: paketleme ve ARM altinlari 0 hata, kapali dongu ARM skaler
   Python'la 100/100 bolumde birebir (ayni glibc), ep0 eylem dizisi birebir.
3. arm-linux-gnueabihf-gcc kartin bayraklariyla, -DSUK_HOST, qemu-arm: NEON dahil dogruluk GECTI; kapali dongude
   NEON = skaler 100/100 (ARM glibc cos/sin x86'dan son bitte farkli olabilir; Python'la ortalama odul %1 icinde).
4. Kart derlemesi (SUK_HOST yok) arm-linux-gnueabihf-gcc -c ile yalnizca derlenir (sahte xparameters.h).
Kullanim: python gen/check_suk.py"""
import glob, os, re, subprocess, sys, tempfile

OUT = "gen/out/suk"
TAG = "su_16_v"
ARM = ["-O2", "-marm", "-mcpu=cortex-a9", "-mfpu=vfpv3", "-mfloat-abi=hard"]
UYARI = ["-Wall", "-Wextra", "-Wno-unused-function"]
INC = ["-I", OUT, "-I", f"{OUT}/klasik", "-I", f"{OUT}/neon"]


def kos(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode:
        print(" ".join(cmd)); print(r.stdout[-3000:]); print(r.stderr[-3000:]); sys.exit(1)
    if r.stderr.strip():
        print(r.stderr.strip()[:3000])
    return r.stdout.replace("\r", "")


def hil(out):
    return {l.split(",")[1]: l.split(",") for l in out.splitlines() if l.startswith("HIL,") and not l.startswith("HIL,yol")}


def main():
    d = tempfile.mkdtemp()
    ok = True
    # 1
    sim = os.path.join(d, "tb")
    kos(["iverilog", "-g2012", "-o", sim, f"hw/tb/tb_pbk_{TAG}.v", f"hw/ip/suk/axi_pbk_{TAG}.v", f"hw/ip/suv/hk_{TAG}.v"])
    o = kos(["vvp", "-n", sim])
    s = [l for l in o.splitlines() if l.startswith("TB_SONUC")]
    print("1. iverilog kabuk + gercek cekirdek:", s[0] if s else o[-500:])
    ok &= bool(s) and "GECTI" in s[0]
    kl = sorted(glob.glob(f"{OUT}/klasik/*_klasik.c"))
    ne = sorted(glob.glob(f"{OUT}/neon/k*_neon.c"))
    # 2
    x86 = os.path.join(d, "x86")
    kos(["gcc", "-O2", "-ffp-contract=off", "-DSUK_HOST", "-DSUK_NO_NEON", *UYARI, *INC, "sw/suk_test.c", *kl, "-o", x86, "-lm"])
    o2 = kos([x86])
    h = hil(o2)["arm_skaler"]
    iyi = "DOGRULUK GECTI" in o2 and h[4] == "100" and h[5] == "100" and h[7] == "500"
    print(f"2. x86: {'DOGRULUK GECTI' if 'DOGRULUK GECTI' in o2 else 'DOGRULUK KALDI'}; ARM skaler ort R {h[2]} (Python {h[3]}), "
          f"R birebir {h[4]}/100, bolum suresi ayni {h[5]}/100, ep0 eylem ilk fark {h[7]} -> {'tamam' if iyi else 'KALDI'}")
    ok &= iyi
    # 3
    arm = os.path.join(d, "arm")
    kos(["arm-linux-gnueabihf-gcc", *ARM, "-DSUK_HOST", "-static", *UYARI, *INC, "sw/suk_test.c", *kl, *ne, "-o", arm, "-lm"])
    o3 = kos(["qemu-arm", "-cpu", "cortex-a9", arm])
    H = hil(o3)
    a, n = H["arm_skaler"], H["arm_neon"]
    m = re.search(r"NEON = ARM skaler (\d+)/100", o3)
    yakin = abs(float(a[2]) - float(a[3])) <= 0.01 * abs(float(a[3]))
    iyi = "DOGRULUK GECTI" in o3 and m and m.group(1) == "100" and yakin
    print("3. qemu-arm: " + "; ".join(l for l in o3.splitlines() if l.startswith("k") or l.startswith("altin")))
    print(f"   {'DOGRULUK GECTI' if 'DOGRULUK GECTI' in o3 else 'DOGRULUK KALDI'}; ARM skaler ort R {a[2]} (Python {a[3]}), "
          f"R birebir {a[4]}/100; NEON = skaler {m.group(1) if m else '?'}/100 -> {'tamam' if iyi else 'KALDI'}")
    ok &= bool(iyi)
    # 4
    open(os.path.join(d, "xparameters.h"), "w").write("#define XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ 666666687\n")
    kos(["arm-linux-gnueabihf-gcc", *ARM, *UYARI, "-I", d, *INC, "-c", "sw/suk_test.c", "-o", os.path.join(d, "kart.o")])
    print("4. kart derlemesi (FPGA ve sure kismi dahil): uyarisiz derlendi")
    open(os.path.join(d, "x86.txt"), "w").write(o2)
    open(os.path.join(d, "arm.txt"), "w").write(o3)
    print(f"ciktilar: {d}")
    print(f"SONUC: {'GECTI' if ok else 'KALDI'}")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
