"""Tum aglar icin: altin vektor uret, C uret, gcc ile derle, altin vektorlerle karsilastir.
Ayrica policy_from_obs (termometre dahil) Python referansiyla gercek/rastgele gozlemlerde sinanir.
Kullanim (repo kokunden): python gen/check_c.py [data/nets/*.json]"""
import glob, os, subprocess, sys, tempfile
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref

CFLAGS = ["-O2", "-std=c99", "-Wall", "-Wextra", "-Werror", "-I", "sw", "-I", "gen/out"]

OBS_MAIN = r"""
#include <stdio.h>
int main(void) {
    float x[POLICY_D];
    while (1) {
        for (int d = 0; d < POLICY_D; d++) if (scanf("%a", &x[d]) != 1) return 0;
        printf("%d\n", policy_from_obs(x));
    }
}
"""


def run(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    if r.returncode not in (0,):
        print(r.stdout, r.stderr)
    return r


def main():
    nets = sys.argv[1:] or sorted(glob.glob("data/nets/*.json"))
    tmp = tempfile.mkdtemp()
    fails = 0
    for path in nets:
        net = ref.load_net(path)
        name = ref.NAMES[net["task"]]
        base = f"{name}_{net['net_id']}_policy"
        run([sys.executable, "gen/golden.py", path])
        run([sys.executable, "gen/gen_c.py", path])
        exe = f"{tmp}/{base}"
        r = run(["gcc", *CFLAGS, "-include", f"{base}.h", "gen/golden_test.c", f"gen/out/{base}.c", "-o", exe])
        if r.returncode:
            fails += 1
            continue
        r = run([exe, f"contract/golden_{name}_{net['net_id']}.txt"])
        print(r.stdout.strip())
        fails += r.returncode != 0
        # termometre dahil yol: gozlem -> eylem
        src = f"{tmp}/obs_main.c"
        open(src, "w").write(OBS_MAIN)
        r = run(["gcc", *CFLAGS, "-include", f"{base}.h", src, f"gen/out/{base}.c", "-o", exe + "_obs"])
        rng = np.random.default_rng(1)
        st = f"data/states/{name}_expert_s0.npz"
        T = net["_T"]
        span = T.max(1) - T.min(1)
        X = (T.min(1) - 0.1 * span + 1.2 * span * rng.random((2000, T.shape[0]))).astype(np.float32)
        X = np.concatenate([X, T.T.astype(np.float32)])  # tam esik degerleri: x > t esitlikte 0 vermeli
        if os.path.exists(st):
            Xs = np.load(st)["X"].astype(np.float32)
            X = np.concatenate([X, Xs[rng.choice(len(Xs), 2000, replace=False)]])
        inp = "\n".join(" ".join(float(v).hex() for v in row) for row in X) + "\n"
        r = subprocess.run([exe + "_obs"], input=inp, capture_output=True, text=True)
        got = np.array(r.stdout.split(), dtype=int)
        want = ref.act(net, X)
        bad = int((got != want).sum()) if len(got) == len(want) else len(want)
        print(f"{net['net_id']} policy_from_obs: {len(X)} gozlem{' (gercek durumlar dahil)' if os.path.exists(st) else ''}, {bad} hata")
        fails += bad != 0
    print("SONUC:", "GECTI" if fails == 0 else f"{fails} HATA")
    sys.exit(fails != 0)


if __name__ == "__main__":
    main()
