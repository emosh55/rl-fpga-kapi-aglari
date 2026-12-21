"""C uretici (sozlesme v1): data/nets/<gorev>_<net_id>.json -> gen/out/<gorev>_<net_id>_policy.{c,h}
Uretilen kod: int policy(const uint32_t in[W]), void policy_scores(const uint32_t in[W], int s[A]),
int policy_from_obs(const float x[D]) (termometre dahil, sw/thermo.h ile ayni kural).
Her kapi tek satir duz C ifadesi; kullanilmayan kapilari derleyici atar. -ffast-math ile derlemeyin.
Kullanim: python gen/gen_c.py data/nets/<dosya>.json [...] [--prefix cp_ --out gen/out/board]"""
import argparse, os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref

# Madde 4 tablosu; a, b 0/1 degerli uint32_t. "^ 1u" = degil.
GATE = {
    0: "0u", 1: "{a} & {b}", 2: "{a} & ({b} ^ 1u)", 3: "{a}", 4: "({a} ^ 1u) & {b}", 5: "{b}",
    6: "{a} ^ {b}", 7: "{a} | {b}", 8: "({a} | {b}) ^ 1u", 9: "({a} ^ {b}) ^ 1u", 10: "{b} ^ 1u",
    11: "{a} | ({b} ^ 1u)", 12: "{a} ^ 1u", 13: "({a} ^ 1u) | {b}", 14: "({a} & {b}) ^ 1u", 15: "1u",
}


def c_float(v):
    """float32 sabiti C'de: 0 ve 1 gibi tam degerlerde de gecerli olsun ("0f" degil "0.0f")."""
    s = f"{float(v):.9g}"
    if not any(ch in s for ch in ".en"):
        s += ".0"
    return s + "f"


def gate_expr(t, a, b):
    return GATE[int(t)].format(a=a, b=b)


def commit():
    try:
        return subprocess.check_output(["git", "rev-parse", "--short", "HEAD"], text=True).strip()
    except Exception:
        return "?"


def used_sets(net):
    """Geriden ileri: her katmanda gercekten kullanilan kapi indeksleri (okunur kod icin)."""
    L = net["_L"]
    used = [None] * (len(L) + 1)
    used[len(L)] = set(range(len(L[-1])))
    for li in range(len(L) - 1, -1, -1):
        s = set()
        for g in used[li + 1]:
            t, a, b = L[li][g]
            if t not in (0, 15):
                if t not in (5, 10):
                    s.add(int(a))
                if t not in (3, 12):
                    s.add(int(b))
        used[li] = s
    return used  # used[0] = kullanilan giris bitleri


def generate(net, prefix=""):
    name = ref.NAMES[net["task"]]
    base = f"{name}_{net['net_id']}_policy"
    D, K = net["encoding"]["obs_dim"], net["encoding"]["thresholds_per_dim"]
    W, A = ref.n_words(net), net["output"]["num_actions"]
    gs = net["output"]["group_size"]
    L = net["_L"]
    used = used_sets(net)
    guard = re.sub(r"[^A-Z0-9_]", "_", base.upper()) + "_H"   # net_id icinde "-" ve "." (ornek _lr0.001) olabilir
    hdr = f"""/* Otomatik uretildi: gen/gen_c.py (commit {commit()}). Elle degistirmeyin.
 * Ag: {net['task']} {net['net_id']}  giris {D}x{K} bit = {W} kelime, katmanlar {[len(l) for l in L]}, eylem {A} */
#ifndef {guard}
#define {guard}
#include <stdint.h>
#define POLICY_D {D}
#define POLICY_K {K}
#define POLICY_W {W}
#define POLICY_A {A}
#define POLICY_NET_ID "{net['net_id']}"
extern const float policy_thresholds[POLICY_D * POLICY_K];
void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A]);
int policy(const uint32_t in[POLICY_W]);
int policy_from_obs(const float x[POLICY_D]);
#endif
"""
    c = [f"/* Otomatik uretildi: gen/gen_c.py (commit {commit()}). Elle degistirmeyin. */",
         f'#include "{base}.h"', '#include "thermo.h"', "",
         "const float policy_thresholds[POLICY_D * POLICY_K] = {"]
    for d in range(D):
        c.append("    " + ", ".join(c_float(t) for t in net["_T"][d]) + ",")
    c += ["};", "", "void policy_scores(const uint32_t in[POLICY_W], int s[POLICY_A])", "{"]
    c.append(f"    /* giris bitleri: {len(used[0])}/{D*K} kullaniliyor (madde 2: i. bit = in[i/32] >> i%32) */")
    for i in sorted(used[0]):
        c.append(f"    const uint32_t x{i} = (in[{i // 32}] >> {i % 32}) & 1u;")
    prev = "x"
    for li, g in enumerate(L):
        cur = f"l{li + 1}_"
        c.append(f"    /* katman {li + 1}: {len(used[li + 1])}/{len(g)} kapi kullaniliyor */")
        for j in sorted(used[li + 1]):
            t, a, b = g[j]
            c.append(f"    const uint32_t {cur}{j} = {gate_expr(t, prev + str(a), prev + str(b))};")
        prev = cur
    for k in range(A):
        terms = [f"{prev}{j}" for j in range(k * gs, (k + 1) * gs)]
        c.append(f"    s[{k}] = (int)(" + " + ".join(terms) + ");")
    c += ["}", "", "int policy(const uint32_t in[POLICY_W])", "{",
          "    int s[POLICY_A];", "    policy_scores(in, s);",
          "    int best = 0;  /* madde 5: esitlikte en kucuk indeks */",
          "    for (int k = 1; k < POLICY_A; k++)", "        if (s[k] > s[best])", "            best = k;",
          "    return best;", "}", "",
          "int policy_from_obs(const float x[POLICY_D])", "{",
          "    uint32_t w[POLICY_W];", "    thermo_encode(x, POLICY_D, POLICY_K, policy_thresholds, w);",
          "    return policy(w);", "}", ""]
    src = "\n".join(c)
    if prefix:  # ayni programa birden fazla ag baglamak icin: cp_policy(), CP_POLICY_W ...
        ren = lambda t: re.sub(r"\bPOLICY_", prefix.upper() + "POLICY_",
                               re.sub(r"\bpolicy(_scores|_from_obs|_thresholds)?\b", lambda m: prefix + m.group(0), t))
        hdr, src = ren(hdr), ren(src)
    return base, hdr, src


def main():
    p = argparse.ArgumentParser()
    p.add_argument("nets", nargs="+")
    p.add_argument("--out", default="gen/out")
    p.add_argument("--prefix", default="", help="isim oneki, ornek cp_ (kart programi icin)")
    a = p.parse_args()
    os.makedirs(a.out, exist_ok=True)
    for path in a.nets:
        net = ref.load_net(path)
        base, hdr, src = generate(net, a.prefix)
        with open(f"{a.out}/{base}.h", "w") as f:
            f.write(hdr)
        with open(f"{a.out}/{base}.c", "w") as f:
            f.write(src)
        u = used_sets(net)
        print(f"{a.out}/{base}.c: kullanilan kapi {[len(s) for s in u[1:]]}, giris biti {len(u[0])}")


if __name__ == "__main__":
    main()
