"""H3: gen/out/klasik C kodunu bilgisayarda dogrular (kart oncesi).
gcc -O2 -Wall -Wextra -Werror ve -fsanitize=undefined ile derler; her ag icin 200 altin gozlem ve 50000 rastgele gozlem
(esik araligi, %50 tasma, nicemli aglarda +-sonsuz da) numpy ile karsilastirilir. sw/klasik_arm.c sozdizimi de denetlenir.
Kullanim: python gen/gen_klasik_c.py && python gen/check_klasik_c.py [--oyun]"""
import ctypes, glob, json, os, subprocess, sys, tempfile
import numpy as np
sys.path.insert(0, os.path.dirname(__file__))
import gen_klasik_c as g

OUT = g.OUT
srcs = sorted(glob.glob(f"{OUT}/*_klasik.c"))
tmp = tempfile.mkdtemp()
libs = {}
for tag, extra in [("O2", []), ("ubsan", ["-fsanitize=undefined", "-fno-sanitize-recover=all"])]:
    so = f"{tmp}/klasik_{tag}.so"
    subprocess.run(["gcc", "-O2", "-std=c99", "-Wall", "-Wextra", "-Werror", "-shared", "-fPIC", "-I", OUT, *extra,
                    *srcs, "-o", so], check=True)
    libs[tag] = ctypes.CDLL(so)
open(f"{tmp}/xparameters.h", "w").write("#define XPAR_CPU_CORTEXA9_CORE_CLOCK_FREQ_HZ 666666687\n")
subprocess.run(["gcc", "-O2", "-std=c99", "-Wall", "-Wextra", "-Werror", "-fsyntax-only", "-I", tmp, "-I", OUT,
                "sw/klasik_arm.c"], check=True)

rng = np.random.default_rng(1)
bad = 0
for i, n in enumerate(g.NETS):
    d = json.load(open(f"data/klasik/{n}.json"))
    name = g.NAMES[d["task"]]
    T = np.asarray(json.load(open(f"data/thresholds_{name}_k16.json"))["thresholds"], dtype=np.float32)
    lo, hi = T[:, 0], T[:, -1]
    D = len(lo)
    X = (lo - 0.5 * (hi - lo) + 2.0 * (hi - lo) * rng.random((50000, D))).astype(np.float32)
    if d["bits"]:
        m = rng.random(X.shape) < 0.01
        X[m] = np.where(rng.random(m.sum()) < 0.5, np.inf, -np.inf).astype(np.float32)
        want = np.argmax(g.forward_int(g.plan(d), g.quant_input(d, X)), 1)
    else:
        want = np.argmax(g.forward_float(d, g.quant_input(d, X)), 1)
    # altin gozlemler: klasik_table.h ile ayni uretim (gen_klasik_c.main ile ayni rng sirasi degil; tablodan okunur)
    errs = {}
    for tag, lib in libs.items():
        f = getattr(lib, f"k{i}_policy_from_obs")
        f.restype, f.argtypes = ctypes.c_int, [ctypes.POINTER(ctypes.c_float)]
        Xc = np.ascontiguousarray(X)
        got = np.array([f(Xc[j].ctypes.data_as(ctypes.POINTER(ctypes.c_float))) for j in range(len(Xc))])
        errs[tag] = int((got != want).sum())
    bad += sum(errs.values())
    print(f"k{i} {name} {d['net_id']} bit {d['bits']}: rastgele 50000 -> O2 {errs['O2']} hata, ubsan {errs['ubsan']} hata")

# altin tablo: C tarafindaki ga ile gx'i ayni kutuphaneyle karsilastir
main_c = f"""#include <stdio.h>
#include "klasik_table.h"
int main(void) {{ int bad = 0;
  for (int k = 0; k < KL_N; k++) for (int i = 0; i < KL_GOLD; i++) bad += kl_nets[k].policy_from_obs(kl_nets[k].gx[i]) != kl_nets[k].ga[i];
  printf("altin %d ag x %d gozlem: %d hata\\n", KL_N, KL_GOLD, bad); return bad != 0; }}"""
open(f"{tmp}/gold.c", "w").write(main_c)
subprocess.run(["gcc", "-O2", "-std=c99", "-Wall", "-Werror", "-I", OUT, f"{tmp}/gold.c", *srcs, "-o", f"{tmp}/gold"],
               check=True)
r = subprocess.run([f"{tmp}/gold"])
bad += r.returncode
# --oyun: C kodu kapali dongude test tohumlarinda (20000-20099) oynar; results/klasik_*.json test_R ile karsilastirilir
if "--oyun" in sys.argv:
    sys.path.insert(0, "train")
    from klasik import play_batch, TEST_SEEDS
    lib = libs["O2"]
    for i, n in enumerate(g.NETS):
        d = json.load(open(f"data/klasik/{n}.json"))
        name = g.NAMES[d["task"]]
        f = getattr(lib, f"k{i}_policy_from_obs")
        f.restype, f.argtypes = ctypes.c_int, [ctypes.POINTER(ctypes.c_float)]
        pol = lambda S: np.array([f(np.ascontiguousarray(r, dtype=np.float32).ctypes.data_as(ctypes.POINTER(ctypes.c_float)))
                                  for r in np.asarray(S, dtype=np.float32)])
        r = play_batch(d["task"], TEST_SEEDS, pol).mean()
        ref = json.load(open(f"results/klasik_{name}_{d['net_id']}.json"))
        print(f"oyun k{i} {name} {d['net_id']}: C test_R {r:.2f}, egitimdeki test_R {ref['test_R']:.2f} "
              f"(norm {ref['test_norm']}), fark {r - ref['test_R']:+.2f}")
print("SONUC:", "GECTI" if bad == 0 else f"KALDI ({bad})")
sys.exit(bad != 0)
