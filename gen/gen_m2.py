"""M2 kart programlari (sw/gatenet_test.c, sw/gatenet_thermo.c) icin tablolar.
m2_table.h: her kapi agi IP'si icin taban adres, ayni agin ARM C kodu (q<i>_ onekiyle) ve 200 altin vektor.
Adresler hw/m2_gatenet.tcl ile ayni olmali.
arm_table.h: FPGA'da IP'si olmayan, secim kumesine gore tau'su secilmis aglar (results/tau_secimi.txt, tohum 0);
yalnizca ARM'da surelenir (r<i>_ onekiyle, 200 altin vektor, kullanilan kapi sayisi).
Kullanim: python gen/gen_m2.py  ->  gen/out/m2/"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref, gen_c

OUT = "gen/out/m2"
IPS = [("data/nets/cartpole_G-2x128_k16_tau8_s0.json", 0x43C00000),
       ("data/nets/acrobot_G-2x128_k16_tau8_s0.json", 0x43C10000),
       ("data/nets/cartpole_G-2x1024_k16_tau23_s0.json", 0x43C20000),
       ("data/nets/acrobot_G-2x1024_k16_tau18_s0.json", 0x43C30000)]
# Secilmis tau'lu aglar; 2x1024 olanlar zaten M2 IP'si (cp t23, ac t18), burada yalnizca ARM'da olculur.
ARM_ONLY = ["data/nets/cartpole_G-2x32_k16_tau3_s0.json", "data/nets/cartpole_G-2x64_k16_tau3_s0.json",
            "data/nets/cartpole_G-2x128_k16_tau2_s0.json", "data/nets/cartpole_G-2x512_k16_tau8_s0.json",
            "data/nets/acrobot_G-2x48_k16_tau3_s0.json", "data/nets/acrobot_G-2x64_k16_tau2_s0.json",
            "data/nets/acrobot_G-2x128_k16_tau2_s0.json", "data/nets/acrobot_G-2x512_k16_tau6_s0.json"]
N_GOLD = 200


def golden(net, pre):
    W, A = ref.n_words(net), net["output"]["num_actions"]
    gp = f"contract/golden_{ref.NAMES[net['task']]}_{net['net_id']}.txt"
    lines = [l.split("|") for l in open(gp) if not l.startswith("#")][::5][:N_GOLD]
    gin = ",".join("{" + ",".join(["0x" + w + "u" for w in r[0].split()] + ["0u"] * (3 - W)) + "}" for r in lines)
    gs = ",".join("{" + ",".join(r[1].split() + ["0"] * (3 - A)) + "}" for r in lines)
    ga = ",".join(r[2].strip() for r in lines)
    return len(lines), [f"static const uint32_t {pre}gin[{len(lines)}][3] = {{{gin}}};",
                        f"static const int16_t {pre}gs[{len(lines)}][3] = {{{gs}}};",
                        f"static const uint8_t {pre}ga[{len(lines)}] = {{{ga}}};"]


def arm_table():
    inc, gold, rows = [], [], []
    for i, path in enumerate(ARM_ONLY):
        net = ref.load_net(path)
        pre = f"r{i}_"
        b, hdr, src = gen_c.generate(net, pre)
        open(f"{OUT}/{b}.h", "w").write(hdr)
        open(f"{OUT}/{b}.c", "w").write(src)
        inc.append(f'#include "{b}.h"')
        u = gen_c.used_sets(net)
        gates = sum(len(x) for x in u[1:])
        n, g = golden(net, pre)
        gold += g
        rows.append(f'    {{"{ref.NAMES[net["task"]]}", "{net["net_id"]}", {ref.n_words(net)}, '
                    f'{net["encoding"]["obs_dim"]}, {gates}, {n}, {pre}policy, {pre}policy_from_obs, '
                    f'{pre}policy_thresholds, {pre}gin, {pre}ga}},')
        print(f"{pre}: {path} kullanilan kapi {gates}")
    h = ["/* Otomatik uretildi: gen/gen_m2.py. Elle degistirmeyin. Yalnizca ARM'da olculen aglar. */",
         "#ifndef ARM_TABLE_H", "#define ARM_TABLE_H", "#include <stdint.h>", *inc, f"#define ARM_N {len(ARM_ONLY)}",
         "typedef struct {", "    const char *task, *net_id;", "    int W, D, gates, n_gold;",
         "    int (*policy)(const uint32_t *);", "    int (*policy_from_obs)(const float *);",
         "    const float *thresholds;", "    const uint32_t (*gin)[3];", "    const uint8_t *ga;", "} arm_net_t;",
         *gold, "static const arm_net_t arm_nets[ARM_N] = {", *rows, "};", "#endif"]
    open(f"{OUT}/arm_table.h", "w").write("\n".join(h) + "\n")


def main():
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        os.remove(os.path.join(OUT, f))
    inc, gold, rows = [], [], []
    for i, (path, base) in enumerate(IPS):
        net = ref.load_net(path)
        pre = f"q{i}_"
        b, hdr, src = gen_c.generate(net, pre)
        open(f"{OUT}/{b}.h", "w").write(hdr)
        open(f"{OUT}/{b}.c", "w").write(src)
        inc.append(f'#include "{b}.h"')
        W, A = ref.n_words(net), net["output"]["num_actions"]
        n, g = golden(net, pre)
        gold += g
        rows.append(f'    {{"{ref.NAMES[net["task"]]}", "{net["net_id"]}", 0x{base:08X}u, {W}, {A}, '
                    f'{net["encoding"]["obs_dim"]}, {n}, {pre}policy, {pre}policy_from_obs, '
                    f'{pre}policy_thresholds, {pre}gin, {pre}gs, {pre}ga}},')
        print(f"{pre}: {path} @0x{base:08X}")
    h = ["/* Otomatik uretildi: gen/gen_m2.py. Elle degistirmeyin. Adresler hw/m2_gatenet.tcl ile ayni. */",
         "#ifndef M2_TABLE_H", "#define M2_TABLE_H", "#include <stdint.h>", *inc, f"#define M2_N {len(IPS)}",
         "typedef struct {", "    const char *task, *net_id;", "    uint32_t base;", "    int W, A, D, n_gold;",
         "    int (*policy)(const uint32_t *);", "    int (*policy_from_obs)(const float *);",
         "    const float *thresholds;", "    const uint32_t (*gin)[3];", "    const int16_t (*gs)[3];",
         "    const uint8_t *ga;", "} m2_net_t;", *gold, "static const m2_net_t m2_nets[M2_N] = {", *rows, "};",
         "#endif"]
    open(f"{OUT}/m2_table.h", "w").write("\n".join(h) + "\n")
    arm_table()


if __name__ == "__main__":
    main()
