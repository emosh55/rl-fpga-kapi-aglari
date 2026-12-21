"""M3 kart programi (sw/gatenet_m3.c) icin tablo: LunarLander (W=4, 4 eylem).
FPGA IP'leri (hw/m3_lunar.tcl ile ayni adresler) ve yalnizca ARM'da surelenen aglar (base = 0).
Her ag icin C kodu (m<i>_ onekiyle), kullanilan kapi sayisi ve 200 altin vektor.
Kullanim: python gen/gen_m3.py  ->  gen/out/m3/"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref, gen_c

OUT = "gen/out/m3"
NETS = [("data/nets/lunarlander_G-2x256_k16_tau8_s0.json", 0x43C00000),    # yeten en kucuk ag (5/5)
        ("data/nets/lunarlander_G-2x1024_k16_tau16_s0.json", 0x43C10000),  # secilmis tau'lu en buyuk ag
        ("data/nets/lunarlander_G-2x128_k16_tau4_s0.json", 0),             # yetmiyor, ARM tarafi
        ("data/nets/lunarlander_G-3x128_k16_tau4_s0.json", 0),             # kesisim bolgesi (~370 kapi)
        ("data/nets/lunarlander_G-2x512_k16_tau8_s0.json", 0)]
N_GOLD = 200


def main():
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        os.remove(os.path.join(OUT, f))
    inc, gold, rows = [], [], []
    for i, (path, base) in enumerate(NETS):
        net = ref.load_net(path)
        pre = f"m{i}_"
        b, hdr, src = gen_c.generate(net, pre)
        open(f"{OUT}/{b}.h", "w").write(hdr)
        open(f"{OUT}/{b}.c", "w").write(src)
        inc.append(f'#include "{b}.h"')
        W, A, D = ref.n_words(net), net["output"]["num_actions"], net["encoding"]["obs_dim"]
        assert W <= 4 and A <= 4 and D <= 8
        gates = sum(len(x) for x in gen_c.used_sets(net)[1:])
        gp = f"contract/golden_{ref.NAMES[net['task']]}_{net['net_id']}.txt"
        lines = [l.split("|") for l in open(gp) if not l.startswith("#")][::5][:N_GOLD]
        gin = ",".join("{" + ",".join(["0x" + w + "u" for w in r[0].split()] + ["0u"] * (4 - W)) + "}" for r in lines)
        gs = ",".join("{" + ",".join(r[1].split() + ["0"] * (4 - A)) + "}" for r in lines)
        ga = ",".join(r[2].strip() for r in lines)
        gold += [f"static const uint32_t {pre}gin[{len(lines)}][4] = {{{gin}}};",
                 f"static const int16_t {pre}gs[{len(lines)}][4] = {{{gs}}};",
                 f"static const uint8_t {pre}ga[{len(lines)}] = {{{ga}}};"]
        rows.append(f'    {{"{ref.NAMES[net["task"]]}", "{net["net_id"]}", 0x{base:08X}u, {W}, {A}, {D}, {gates}, '
                    f'{len(lines)}, {pre}policy, {pre}policy_from_obs, {pre}policy_thresholds, {pre}gin, {pre}gs, {pre}ga}},')
        print(f"{pre}: {path} " + (f"@0x{base:08X}" if base else "yalnizca ARM") + f", kullanilan kapi {gates}")
    h = ["/* Otomatik uretildi: gen/gen_m3.py. Elle degistirmeyin. Adresler hw/m3_lunar.tcl ile ayni; base 0 = yalnizca ARM. */",
         "#ifndef M3_TABLE_H", "#define M3_TABLE_H", "#include <stdint.h>", *inc, f"#define M3_N {len(NETS)}",
         "typedef struct {", "    const char *task, *net_id;", "    uint32_t base;", "    int W, A, D, gates, n_gold;",
         "    int (*policy)(const uint32_t *);", "    int (*policy_from_obs)(const float *);",
         "    const float *thresholds;", "    const uint32_t (*gin)[4];", "    const int16_t (*gs)[4];",
         "    const uint8_t *ga;", "} m3_net_t;", *gold, "static const m3_net_t m3_nets[M3_N] = {", *rows, "};",
         "#endif"]
    open(f"{OUT}/m3_table.h", "w").write("\n".join(h) + "\n")


if __name__ == "__main__":
    main()
