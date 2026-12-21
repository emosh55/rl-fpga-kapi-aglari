"""NEON taban cizgisinin bilgisayar denetimi: sw/neon_arm.c'yi -DNEON_HOST ile ARM icin derler (arm-linux-gnueabihf-gcc,
kartla ayni cekirdek ve FPU bayraklari: -O2 -marm -mcpu=cortex-a9 -mfpu=vfpv3 -mfloat-abi=hard; NEON yalnizca
#pragma'li dosyalarda) ve qemu-arm -cpu cortex-a9 altinda kosar. Kartla ayni dogruluk denetimleri, daha cok gozlemle:
termometre 200000 gozlem x 3 gorev, klasik aglar 200 altin + 100000 rastgele gozlem x 16 ag.
Ayrica uretilen NEON kodunun gercekten NEON komutu icerdigini ve skaler klasik kodun icermedigini denetler.
Gereken: apt install gcc-arm-linux-gnueabihf qemu-user. Once: python gen/gen_klasik_c.py && python gen/gen_klasik_neon.py
Kullanim: python gen/check_neon.py"""
import glob, os, re, subprocess, sys, tempfile

CC = "arm-linux-gnueabihf-gcc"
FLAGS = ["-O2", "-marm", "-mcpu=cortex-a9", "-mfpu=vfpv3", "-mfloat-abi=hard", "-Wall", "-Wextra", "-Wno-unused-function"]


def objdump_has_neon(obj):
    d = subprocess.run(["arm-linux-gnueabihf-objdump", "-d", obj], capture_output=True, text=True, check=True).stdout
    return bool(re.search(r"\tv(mlal|mla|cgt|add|sub|shl|rshr|max|min|ld1|st1|padd|cvt)\.[a-z0-9]+\s+[qd]", d))


def main():
    klasik = sorted(glob.glob("gen/out/klasik/*_klasik.c"))
    neon = sorted(glob.glob("gen/out/neon/k*_neon.c"))
    assert len(klasik) == 16 and len(neon) == 16, (len(klasik), len(neon))
    d = tempfile.mkdtemp()
    inc = ["-I", "sw", "-I", "gen/out/klasik", "-I", "gen/out/neon"]
    objs = []
    for src in ["sw/neon_arm.c", "sw/thermo_neon.c", *klasik, *neon]:
        o = os.path.join(d, os.path.basename(src)[:-2] + ".o")
        r = subprocess.run([CC, *FLAGS, "-DNEON_HOST", *inc, "-c", src, "-o", o], capture_output=True, text=True)
        if r.returncode or r.stderr.strip():
            print(f"{src}:\n{r.stderr}")
            if r.returncode:
                sys.exit(1)
        objs.append((src, o))
    bad = [s for s, o in objs if ("neon" in os.path.basename(s) and s != "sw/neon_arm.c") != objdump_has_neon(o)]
    print(f"NEON komutu denetimi: {'GECTI' if not bad else 'KALDI ' + str(bad)} "
          f"(NEON dosyalarinda var, sw/neon_arm.c ve skaler klasik kodda yok)")
    exe = os.path.join(d, "neon_host")
    subprocess.run([CC, *FLAGS, "-static", *[o for _, o in objs], "-o", exe], check=True)
    r = subprocess.run(["qemu-arm", "-cpu", "cortex-a9", exe], capture_output=True, text=True)
    out = r.stdout.replace("\r", "")
    print(out)
    ok = r.returncode == 0 and "DOGRULUK GECTI" in out and not bad
    print(f"SONUC: {'GECTI' if ok else 'KALDI'}")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
