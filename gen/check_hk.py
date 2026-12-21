"""gen/gen_hk.py ciktilarinin bulut denetimi (kart ve Vivado yok):
1. iverilog: her AXI-Lite kabugu, ayni portlu davranissal sahte cekirdekle (hw/tb/mock_hk_*.v, tamsayi basvurusuyla ayni
   hesap) 200 altin vektorde. Gercek HLS cekirdegiyle benzetim laptopta hw/h3_hk.tcl icinde (xsim) yapilir.
2. qemu-arm (cortex-a9, kartla ayni bayraklar): hk_table.h'deki paketleme fonksiyonlari altin kelimeleri, klasik C ve
   NEON kodu altin eylemleri veriyor mu; kart programi sw/hk_test.c derleniyor mu (-Wall -Werror, sahte xparameters.h).
Kullanim: python gen/check_hk.py"""
import glob, os, re, subprocess, sys, tempfile

TAGS = ["cp_lin4", "ac_lin4", "ll_lin4", "ll_32"]
ARM = ["arm-linux-gnueabihf-gcc", "-O2", "-marm", "-mcpu=cortex-a9", "-mfpu=vfpv3", "-mfloat-abi=hard", "-Wall", "-Werror"]
HARNESS = r"""
#include <stdio.h>
#include "hk_table.h"
int main(void)
{
    int bad = 0;
    for (int k = 0; k < HK_N; k++) {
        const hk_ip_t *n = &hk_ips[k];
        int ep = 0, ea = 0, en = 0;
        for (int i = 0; i < HK_GOLD; i++) {
            uint32_t w[2] = {0, 0};
            n->pack(n->gx[i], w);
            for (int j = 0; j < n->W; j++) ep += w[j] != n->gw[i][j];
            ea += n->policy_from_obs(n->gx[i]) != n->ga[i];
            if (n->policy_neon) en += n->policy_neon(n->gx[i]) != n->ga[i];
        }
        printf("%s: paketleme %d, ARM %d, NEON %d hata\n", n->tag, ep, ea, en);
        bad += ep + ea + en;
    }
    printf("QEMU %s\n", bad ? "KALDI" : "GECTI");
    return bad != 0;
}
"""


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def main():
    tmp = tempfile.mkdtemp()
    fails = 0
    for t in TAGS:
        mod = f"hk_{t}"
        r = run(["iverilog", "-g2005", "-o", f"{tmp}/{t}", f"hw/tb/tb_hk_{t}.v", f"hw/ip/hk/axi_hk_{t}.v", f"hw/tb/mock_{mod}.v"])
        if r.returncode:
            print(r.stdout, r.stderr); fails += 1; continue
        r = run(["vvp", "-n", f"{tmp}/{t}"], timeout=300)
        m = re.search(r"TB_SONUC.*", r.stdout)
        print(m[0] if m else r.stdout[-500:])
        fails += not (m and "GECTI" in m[0])
    ks = sorted(set(re.findall(r'#include "(k\d+)_klasik.h"', open("gen/out/hk/hk_table.h").read())))
    ns = sorted(set(re.findall(r'#include "(k\d+)_neon.h"', open("gen/out/hk/hk_table.h").read())))
    srcs = []
    for k in ks:   # klasik C dosyalari ag adiyla, basliklari kN adiyla
        hit = [f for f in glob.glob("gen/out/klasik/*_klasik.c") if f'#include "{k}_klasik.h"' in open(f).read()]
        assert len(hit) == 1, (k, hit)
        srcs.append(hit[0])
    srcs += [f"gen/out/neon/{k}_neon.c" for k in ns]
    open(f"{tmp}/h.c", "w").write(HARNESS)
    inc = ["-Igen/out/hk", "-Igen/out/klasik", "-Igen/out/neon"]
    r = run([*ARM, "-static", *inc, f"{tmp}/h.c", *srcs, "-o", f"{tmp}/h", "-lm"])
    if r.returncode:
        print(r.stdout, r.stderr); fails += 1
    else:
        r = run(["qemu-arm", "-cpu", "cortex-a9", f"{tmp}/h"], timeout=120)
        print(r.stdout.strip())
        fails += r.returncode != 0
    open(f"{tmp}/xparameters.h", "w").write("#define XPAR_CPU_CORE_CLOCK_FREQ_HZ 650000000\n")
    r = run([*ARM, "-c", f"-I{tmp}", *inc, "sw/hk_test.c", "-o", f"{tmp}/hk_test.o"])
    print("sw/hk_test.c derleme:", "TAMAM" if r.returncode == 0 else "HATA\n" + r.stderr)
    fails += r.returncode != 0
    print("SONUC:", "GECTI" if fails == 0 else "KALDI")
    sys.exit(fails != 0)


if __name__ == "__main__":
    main()
