"""Kesisim taramasi icin kart kodu: verilen aglarin hepsini tek programa koyar (sw/sweep_timing.c).
Her ag n<i>_ onekiyle uretilir; gen/out/sweep/sweep_table.h agi, fonksiyonlarini ve 64 altin vektoru listeler.
Kullanim: python gen/gen_sweep.py data/nets/cartpole_G-2x128*.json data/nets_random/*.json"""
import os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref, gen_c

OUT = "gen/out/sweep"
N_GOLD = 64


def main():
    paths = sys.argv[1:]
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        os.remove(f"{OUT}/{f}")
    rng = np.random.default_rng(7)
    inc, decl, gold, rows = [], [], [], []
    for i, path in enumerate(paths):
        net = ref.load_net(path)
        pre = f"n{i}_"
        base, hdr, src = gen_c.generate(net, pre)
        open(f"{OUT}/{base}.h", "w").write(hdr)
        open(f"{OUT}/{base}.c", "w").write(src)
        inc.append(f'#include "{base}.h"')
        W, A, B = ref.n_words(net), net["output"]["num_actions"], ref.n_bits(net)
        D = net["encoding"]["obs_dim"]
        T = net["_T"]
        span = T.max(1) - T.min(1)
        X = (T.min(1) - 0.1 * span + 1.2 * span * rng.random((N_GOLD // 2, D))).astype(np.float32)
        Wd = np.concatenate([ref.bits_to_words(ref.encode_bits(net, X)),
                             rng.integers(0, 2**32, (N_GOLD // 2, W), dtype=np.uint64).astype(np.uint32)])
        if B % 32:
            Wd[:, -1] &= np.uint32((1 << (B % 32)) - 1)
        Wp = np.zeros((N_GOLD, 3), dtype=np.uint32)
        Wp[:, :W] = Wd
        s, a = ref.eval_words(net, Wd)
        Sp = np.zeros((N_GOLD, 3), dtype=np.int64)
        Sp[:, :A] = s
        gold.append(f"static const uint32_t {pre}gin[{N_GOLD}][3] = {{" +
                    ",".join("{" + ",".join(f"0x{x:08x}u" for x in r) + "}" for r in Wp) + "};")
        gold.append(f"static const int16_t {pre}gs[{N_GOLD}][3] = {{" +
                    ",".join("{" + ",".join(str(x) for x in r) + "}" for r in Sp) + "};")
        gold.append(f"static const uint8_t {pre}ga[{N_GOLD}] = {{" + ",".join(str(x) for x in a) + "};")
        u = gen_c.used_sets(net)
        gates = sum(len(x) for x in u[1:])
        widths = [len(l) for l in net["_L"]]
        rows.append(f'    {{"{ref.NAMES[net["task"]]}", "{net["net_id"]}", {W}, {A}, {D}, {gates}, '
                    f'{sum(widths)}, {pre}policy, {pre}policy_scores, {pre}policy_thresholds, '
                    f'{pre}gin, {pre}gs, {pre}ga}},')
        print(f"{pre}: {path} katman {widths}, kullanilan kapi {gates}")
    h = ["/* Otomatik uretildi: gen/gen_sweep.py. Elle degistirmeyin. */", "#ifndef SWEEP_TABLE_H",
         "#define SWEEP_TABLE_H", "#include <stdint.h>", *inc,
         f"#define SWEEP_N {len(paths)}", f"#define SWEEP_GOLD {N_GOLD}",
         "typedef struct {", "    const char *task, *net_id;", "    int W, A, D, gates_used, gates_total;",
         "    int (*policy)(const uint32_t *);", "    void (*scores)(const uint32_t *, int *);",
         "    const float *thresholds;", "    const uint32_t (*gin)[3];", "    const int16_t (*gs)[3];",
         "    const uint8_t *ga;", "} sweep_net_t;", *gold,
         "static const sweep_net_t sweep_nets[SWEEP_N] = {", *rows, "};", "#endif"]
    open(f"{OUT}/sweep_table.h", "w").write("\n".join(h) + "\n")


if __name__ == "__main__":
    main()
