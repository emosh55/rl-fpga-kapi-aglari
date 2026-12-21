"""H3: klasik ogrenci aglari (train/klasik.py, data/klasik/*.json) icin ARM C kodu ve kart tablosu.
Nicemli aglar tamsayi aritmetigiyle (ap_fixed ile birebir: AP_RND, AP_SAT, tam birikec), float aglar float32 ile.
Giris: q = sat(floor((x - mu) / std * 32 + 0.5)) (ap_fixed<8,3>); float32 islem sirasi train/klasik.py ile ayni.
Dogrulama icin her ag 200 altin gozlem tasir (esik araligindan rastgele, numpy ile ayni kurallarla hesaplanmis eylem).
Kullanim: python gen/gen_klasik_c.py  ->  gen/out/klasik/"""
import json, os, sys
import numpy as np

OUT = "gen/out/klasik"
NAMES = {"CartPole-v1": "cartpole", "Acrobot-v1": "acrobot", "LunarLander-v3": "lunarlander", "PendubotT6-v0": "pendubot_t6", "CartPoleSwingUp-v0": "swingup",
         "PendubotT6R-v0": "pendubot_t6r"}
ESIK_ADI = {"pendubot_t6r": "pendubot_t6"}   # altin gozlem araligi: gurbuz ustanin esik dosyasi yok, ayni gorevin araligi
NETS = [f"{t}_K-{h}_s0" for t, hs in [
    ("cartpole", ["lin_b4", "lin_b8", "lin_b0", "16_b8", "16x16_b8"]),
    ("acrobot", ["lin_b4", "lin_b8", "lin_b0", "16_b8", "16x16_b8"]),
    ("lunarlander", ["lin_b4", "lin_b8", "lin_b0", "32_b8", "64x64_b8", "64x64_b0"])] for h in hs]
N_GOLD = 200
B_FRAC = 10                      # sapma ap_fixed<16,6> -> 10 kesir biti
IN_FRAC, IN_LO, IN_HI = 5, -128, 127


def ints(t):  # "ap_fixed<8,2>" -> (8, 2)
    a, b = t[t.index("<") + 1:-1].split(",")
    return int(a), int(b)


def quant_input(d, X):
    assert d["input"]["type"] in ("float", "ap_fixed<8,3>"), \
        f"{d['net_id']}: giris turu {d['input']['type']} bu uretecte yok (yalnizca ap_fixed<8,3>; IN_FRAC/IN_LO/IN_HI genellestirilmeli)"
    mu, sd = np.float32(d["input"]["mu"]), np.float32(d["input"]["std"])
    xn = (X.astype(np.float32) - mu) / sd                       # float32, train/klasik.py ile ayni sira
    if not d["bits"]:
        return xn
    t = xn * np.float32(32) + np.float32(0.5)
    return np.clip(np.floor(t), IN_LO, IN_HI).astype(np.int64)  # tamsayi, kesir 5


def plan(d):
    """Her katman icin tamsayi agirlik, sapma ve kaydirmalar."""
    F_in, P = IN_FRAC, []
    for L in d["layers"]:
        b, Iw = ints(L["w_type"])
        Fw = b - Iw
        W = np.asarray(L["W"]) * 2.0 ** Fw
        B = np.asarray(L["b"]) * 2.0 ** B_FRAC
        assert np.all(W == np.round(W)) and np.all(B == np.round(B))
        Fp = Fw + F_in
        F = max(Fp, B_FRAC)
        p = {"W": W.astype(np.int64), "B": B.astype(np.int64), "sh_acc": F - Fp, "sh_b": F - B_FRAC, "F": F,
             "relu": L["relu"]}
        if L["relu"]:
            ba, Ia = ints(L["a_type"])
            p["Fo"], p["amax"] = ba - Ia, 2 ** ba - 1
            F_in = p["Fo"]
        P.append(p)
    return P


def forward_int(P, q):
    h = q
    for p in P:
        acc = (h @ p["W"].T) * (1 << p["sh_acc"]) + p["B"] * (1 << p["sh_b"])
        if p["relu"]:
            acc = np.maximum(acc, 0)
            s = p["F"] - p["Fo"]
            h = (acc + (1 << (s - 1))) >> s if s > 0 else acc << (-s)
            h = np.minimum(h, p["amax"])
        else:
            h = acc
    return h


def forward_float(d, xn, seq=True):
    """seq=True: C ile ayni toplama sirasi (s = 0; s += W[o][k] * h[k], k = 0..; s += b), float32, FMA yok."""
    h = xn.astype(np.float32)
    for L in d["layers"]:
        W, b = np.float32(L["W"]), np.float32(L["b"])
        if seq:
            s = np.zeros((h.shape[0], W.shape[0]), np.float32)
            for k in range(W.shape[1]):
                s = s + W[:, k][None, :] * h[:, k][:, None]
            h = s + b
        else:
            h = h @ W.T + b
        if L["relu"]:
            h = np.maximum(h, np.float32(0))
    return h


def gen_c(d, pre):
    D, A = len(d["input"]["mu"]), d["layers"][-1]["n_out"]
    c = [f"/* Otomatik uretildi: gen/gen_klasik_c.py. {d['task']} {d['net_id']} (bit {d['bits']}). */",
         "#include <stdint.h>", f'#include "{pre}klasik.h"',
         f"static const float {pre}mu[{D}] = {{{', '.join(repr(float(np.float32(v))) + 'f' for v in d['input']['mu'])}}};",
         f"static const float {pre}sd[{D}] = {{{', '.join(repr(float(np.float32(v))) + 'f' for v in d['input']['std'])}}};"]
    body = [f"int {pre}policy_from_obs(const float *x)", "{"]
    if d["bits"]:
        P = plan(d)
        bound = 0
        h_max = np.full(D, 128)
        for i, p in enumerate(P):
            n_out, n_in = p["W"].shape
            c.append(f"static const int8_t {pre}W{i}[{n_out}][{n_in}] = {{" +
                     ", ".join("{" + ", ".join(map(str, r)) + "}" for r in p["W"]) + "};")
            c.append(f"static const int32_t {pre}B{i}[{n_out}] = {{{', '.join(map(str, p['B'] * (1 << p['sh_b'])))}}};   /* sapma << {p['sh_b']} */")
            assert np.abs(p["W"]).max() <= 128
            bound = max(bound, int((np.abs(p["W"]) @ h_max).max() * (1 << p["sh_acc"]) + np.abs(p["B"]).max() * (1 << p["sh_b"])))
            h_max = np.full(n_out, p.get("amax", 0) + 1)
        assert bound < 2 ** 31, f"{d['net_id']}: birikec int32'yi asabilir ({bound})"
        body += [f"    int32_t h0[{D}];",
                 f"    for (int i = 0; i < {D}; i++) {{",
                 f"        float t = (x[i] - {pre}mu[i]) / {pre}sd[i] * 32.0f + 0.5f;",
                 f"        if (t < {IN_LO}.0f) t = {IN_LO}.0f; else if (t > {IN_HI}.0f) t = {IN_HI}.0f;   /* tamsayi sinirla: floor(sat(t)) = sat(floor(t)) */",
                 "        int32_t q = (int32_t)t; if ((float)q > t) q--;   /* floor, libm'siz */",
                 "        h0[i] = q;", "    }"]
        prev, n_prev = "h0", D
        for i, p in enumerate(P):
            n_out = p["W"].shape[0]
            body += [f"    int32_t h{i + 1}[{n_out}];", f"    for (int o = 0; o < {n_out}; o++) {{", "        int32_t s = 0;",
                     f"        for (int k = 0; k < {n_prev}; k++) s += {pre}W{i}[o][k] * {prev}[k];",
                     f"        s = s * {1 << p['sh_acc']} + {pre}B{i}[o];" if p["sh_acc"] else f"        s += {pre}B{i}[o];"]
            if p["relu"]:
                sh = p["F"] - p["Fo"]
                rnd = f"(s + {1 << (sh - 1)}) >> {sh}" if sh > 0 else f"s * {1 << -sh}"   # s >= 0 burada
                body += ["        if (s < 0) s = 0;", f"        s = {rnd};", f"        if (s > {p['amax']}) s = {p['amax']};"]
            body += [f"        h{i + 1}[o] = s;", "    }"]
            prev, n_prev = f"h{i + 1}", n_out
    else:
        body += [f"    float h0[{D}];", f"    for (int i = 0; i < {D}; i++) h0[i] = (x[i] - {pre}mu[i]) / {pre}sd[i];"]
        prev, n_prev = "h0", D
        for i, L in enumerate(d["layers"]):
            n_out = L["n_out"]
            W = np.float32(L["W"])
            c.append(f"static const float {pre}W{i}[{n_out}][{n_prev}] = {{" +
                     ", ".join("{" + ", ".join(repr(float(v)) + "f" for v in r) + "}" for r in W) + "};")
            c.append(f"static const float {pre}B{i}[{n_out}] = {{{', '.join(repr(float(v)) + 'f' for v in np.float32(L['b']))}}};")
            body += [f"    float h{i + 1}[{n_out}];", f"    for (int o = 0; o < {n_out}; o++) {{",
                     "        float s = 0.0f;", f"        for (int k = 0; k < {n_prev}; k++) s += {pre}W{i}[o][k] * {prev}[k];",
                     f"        s += {pre}B{i}[o];"]
            if L["relu"]:
                body += ["        if (s < 0.0f) s = 0.0f;"]
            body += [f"        h{i + 1}[o] = s;", "    }"]
            prev, n_prev = f"h{i + 1}", n_out
    body += [f"    int best = 0;", f"    for (int a = 1; a < {A}; a++) if ({prev}[a] > {prev}[best]) best = a;   /* esitlikte en kucuk */",
             "    return best;", "}"]
    h = [f"#ifndef {pre.upper()}KLASIK_H", f"#define {pre.upper()}KLASIK_H",
         f"int {pre}policy_from_obs(const float *x);", "#endif"]
    return "\n".join(c + body) + "\n", "\n".join(h) + "\n"


def main(nets=None, out=None):
    """nets/out: baska bir kart paketi icin (gen/gen_pb_kart.py); varsayilan 16 ag -> gen/out/klasik."""
    NETS_, OUT = nets or NETS, out or globals()["OUT"]
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        os.remove(os.path.join(OUT, f))
    rng = np.random.default_rng(0)
    inc, gold, rows = [], [], []
    for i, n in enumerate(NETS_):
        d = json.load(open(f"data/klasik/{n}.json"))
        name = NAMES[d["task"]]
        T = np.asarray(json.load(open(f"data/thresholds_{ESIK_ADI.get(name, name)}_k16.json"))["thresholds"],
                       dtype=np.float32)
        lo, hi = T[:, 0], T[:, -1]
        X = (lo - 0.1 * (hi - lo) + 1.2 * (hi - lo) * rng.random((N_GOLD, len(lo)))).astype(np.float32)
        pre = f"k{i}_"
        if d["bits"]:
            out = forward_int(plan(d), quant_input(d, X))
            # numpy kayan nokta benzetimiyle (train/klasik.py disa aktarim kontrolu) ayni olmali
            h = quant_input(d, X) / 32.0
            for L in d["layers"]:
                h = h @ np.asarray(L["W"]).T + np.asarray(L["b"])
                if L["relu"]:
                    ba, Ia = ints(L["a_type"]); s = 2.0 ** (ba - Ia)
                    h = np.clip(np.floor(np.maximum(h, 0) * s + 0.5), 0, 2 ** ba - 1) / s
            assert np.array_equal(np.argmax(out, 1), np.argmax(h, 1)), n
        else:
            out = forward_float(d, quant_input(d, X))
            nd = int((np.argmax(out, 1) != np.argmax(forward_float(d, quant_input(d, X), seq=False), 1)).sum())
            if nd:
                print(f"  not: {n} sirali/BLAS float toplamada {nd} esitlige yakin farkli eylem (altin = sirali)")
        act = np.argmax(out, 1)
        src, hdr = gen_c(d, pre)
        open(f"{OUT}/{name}_{d['net_id']}_klasik.c", "w").write(src)
        open(f"{OUT}/{pre}klasik.h", "w").write(hdr)
        inc.append(f'#include "{pre}klasik.h"')
        gold += [f"static const float {pre}gx[{N_GOLD}][8] = {{" + ", ".join(
                     "{" + ", ".join(repr(float(v)) + "f" for v in list(r) + [0.0] * (8 - len(r))) + "}" for r in X) + "};",
                 f"static const uint8_t {pre}ga[{N_GOLD}] = {{{', '.join(map(str, act))}}};",
                 f"static const float {pre}lo[{len(lo)}] = {{{', '.join(repr(float(v)) + 'f' for v in lo)}}};",
                 f"static const float {pre}hi[{len(lo)}] = {{{', '.join(repr(float(v)) + 'f' for v in hi)}}};"]
        macs = sum(L["n_in"] * L["n_out"] for L in d["layers"])
        rows.append(f'    {{"{name}", "{d["net_id"]}", {d["bits"]}, {len(lo)}, {macs}, {pre}policy_from_obs, '
                    f'(const float (*)[8]){pre}gx, {pre}ga, {pre}lo, {pre}hi}},')
        print(f"{pre}: {name} {d['net_id']} bit {d['bits']} MAC {macs}")
    h = ["/* Otomatik uretildi: gen/gen_klasik_c.py. Elle degistirmeyin. */", "#ifndef KLASIK_TABLE_H",
         "#define KLASIK_TABLE_H", "#include <stdint.h>", *inc, f"#define KL_N {len(NETS_)}", f"#define KL_GOLD {N_GOLD}",
         "typedef struct {", "    const char *task, *net_id;", "    int bits, D, macs;",
         "    int (*policy_from_obs)(const float *);", "    const float (*gx)[8];", "    const uint8_t *ga;", "    const float *lo, *hi;   /* esik araligi (rastgele gozlem icin) */", "} kl_net_t;",
         *gold, "static const kl_net_t kl_nets[KL_N] = {", *rows, "};", "#endif"]
    open(f"{OUT}/klasik_table.h", "w").write("\n".join(h) + "\n")


if __name__ == "__main__":
    main()
