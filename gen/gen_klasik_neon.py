"""NEON taban cizgisi: gen/gen_klasik_c.py'deki 16 klasik ag icin NEON (ARMv7 Advanced SIMD) C kodu + termometre esikleri.
Her ag icin kN_policy_neon(const float *x) uretilir; kN_policy_from_obs (gen/out/klasik) ile AYNI eylemi verir:
  - nicemli aglar: giris (x - mu) / sd skaler VFP'de (NEON'da bolme yok; ayni islem, ayni yuvarlama), sonra * 32 + 0.5,
    sinirlama ve floor NEON'da (ayni float islemleri; NEON denormali sifira yuvarlar ama bu q'yu degistirmez, bkz. not);
    katmanlar int16 x int16 -> int32 vmlal ile (tam tamsayi, toplama sirasi sonucu degistirmez); ReLU, AP_RND (vrshr =
    (s + 2^(k-1)) >> k), AP_SAT ayni.
  - float aglar: her cikis icin toplama sirasi skalerle ayni (s = 0; s += W[o][k] * h[k], k = 0..; s += b), NEON VMLA
    birlesik degil (carpim yuvarlanir, sonra toplanir) = VFP ile ayni. Tek fark NEON'un denormallari sifirlamasi; bu
    yuzden esitlik kartta ve qemu'da sinanir (gen/check_neon.py), varsayilmaz.
Cikti gen/out/neon/: kN_neon.c, kN_neon.h, neon_table.h (kn_neon[KL_N]), neon_esik.h (3 gorevin K=16 esikleri).
Not (nicemleme): t = q * 32 + 0.5'te q denormalse NEON q'yu 0 alir; dogru sonuc da 0.5 +- (2^-121'den kucuk) = 0.5'e
yuvarlanir, floor ikisinde de 0. Bolme ve cikarma skaler oldugu icin baska fark yok.
Kullanim: python gen/gen_klasik_neon.py  (once gen/gen_klasik_c.py)"""
import json, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_klasik_c as gk

OUT = "gen/out/neon"
PRAGMA = ['#pragma GCC target("fpu=neon")', "#include <arm_neon.h>", "#include <stdint.h>",
          "#ifndef __ARM_NEON", '#error "NEON acilamadi: #pragma GCC target(\\"fpu=neon\\") bu derleyicide calismadi"',
          "#endif"]
AL = "__attribute__((aligned(16)))"


def pad4(n):
    return (n + 3) // 4 * 4


def ffmt(v):
    return repr(float(np.float32(v))) + "f"


def gen_int(d, pre):
    D, P = len(d["input"]["mu"]), gk.plan(d)
    Dp = pad4(D)
    c = [f"/* Otomatik uretildi: gen/gen_klasik_neon.py. {d['task']} {d['net_id']} (bit {d['bits']}). */", *PRAGMA,
         f'#include "{pre}neon.h"',
         f"static const float {pre}nmu[{D}] = {{{', '.join(ffmt(v) for v in d['input']['mu'])}}};",
         f"static const float {pre}nsd[{D}] = {{{', '.join(ffmt(v) for v in d['input']['std'])}}};"]
    n_in = D
    for i, p in enumerate(P):
        n_out = p["W"].shape[0]
        op, ip = pad4(n_out), pad4(n_in)
        WT = np.zeros((ip, op), np.int64)
        WT[:n_in, :n_out] = p["W"].T
        B = np.zeros(op, np.int64)
        B[:n_out] = p["B"] * (1 << p["sh_b"])
        assert np.abs(WT).max() <= 128
        c.append(f"static const int16_t {pre}nW{i}[{ip}][{op}] {AL} = {{" +
                 ", ".join("{" + ", ".join(map(str, r)) + "}" for r in WT) + "};")
        c.append(f"static const int32_t {pre}nB{i}[{op}] {AL} = {{{', '.join(map(str, B))}}};")
        n_in = n_out
    b = [f"int {pre}policy_neon(const float *x)", "{",
         f"    float t[{Dp}] {AL};",
         f"    for (int i = 0; i < {D}; i++) t[i] = (x[i] - {pre}nmu[i]) / {pre}nsd[i];   /* skaler VFP, skaler kodla ayni */"]
    b += [f"    t[{i}] = 0.0f;" for i in range(D, Dp)]
    b += ["    const float32x4_t c32 = vdupq_n_f32(32.0f), c05 = vdupq_n_f32(0.5f);",
          f"    const float32x4_t lo = vdupq_n_f32({gk.IN_LO}.0f), hi = vdupq_n_f32({gk.IN_HI}.0f);",
          f"    int16_t h0[{Dp}] {AL};",
          f"    for (int v = 0; v < {Dp // 4}; v++) {{",
          "        float32x4_t u = vaddq_f32(vmulq_f32(vld1q_f32(t + 4 * v), c32), c05);",
          "        u = vmaxq_f32(vminq_f32(u, hi), lo);",
          "        int32x4_t q = vcvtq_s32_f32(u);                                        /* sifira dogru */",
          "        q = vaddq_s32(q, vreinterpretq_s32_u32(vcgtq_f32(vcvtq_f32_s32(q), u)));   /* floor */",
          "        vst1_s16(h0 + 4 * v, vmovn_s32(q));", "    }"]
    n_in, prev = D, "h0"
    for i, p in enumerate(P):
        n_out = p["W"].shape[0]
        op, ip = pad4(n_out), pad4(n_in)
        last = i == len(P) - 1
        hname = f"h{i + 1}"
        b += [f"    {'int32_t' if last else 'int16_t'} {hname}[{op}] {AL};   /* katman {i}: {n_in} -> {n_out} */"]

        def body(nb, wexpr, oexpr):
            r = [f"            const int16_t *w = {wexpr};"]
            r += [f"            int32x4_t a{q} = vdupq_n_s32(0);" for q in range(nb)]
            for k in range(n_in):
                if k % 4 == 0:
                    r.append(f"            const int16x4_t g{k // 4} = vld1_s16({prev} + {k});")
                r += [f"            a{q} = vmlal_lane_s16(a{q}, vld1_s16(w + {k * op + 4 * q}), g{k // 4}, {k % 4});"
                      for q in range(nb)]
            for q in range(nb):
                ob = f"({oexpr} + {4 * q})"
                if p["sh_acc"]:
                    r.append(f"            a{q} = vshlq_n_s32(a{q}, {p['sh_acc']});")
                r.append(f"            a{q} = vaddq_s32(a{q}, vld1q_s32(&{pre}nB{i}[{ob}]));")
                if p["relu"]:
                    sh = p["F"] - p["Fo"]
                    r.append(f"            a{q} = vmaxq_s32(a{q}, vdupq_n_s32(0));")
                    if sh > 0:
                        r.append(f"            a{q} = vrshrq_n_s32(a{q}, {sh});   /* (s + 2^{sh - 1}) >> {sh}, AP_RND */")
                    elif sh < 0:
                        r.append(f"            a{q} = vshlq_n_s32(a{q}, {-sh});")
                    r += [f"            a{q} = vminq_s32(a{q}, vdupq_n_s32({p['amax']}));   /* AP_SAT */",
                          f"            vst1_s16({hname} + {ob}, vmovn_s32(a{q}));"]
                else:
                    r.append(f"            vst1q_s32({hname} + {ob}, a{q});")
            return r
        nblk = op // 4
        nfull, tail = nblk // 4, nblk % 4
        if nfull:
            b += [f"    for (int og = 0; og < {nfull}; og++) {{   /* 4 blok = 16 cikis ayni anda: bagimsiz biriktericiler */"]
            b += body(4, f"&{pre}nW{i}[0][16 * og]", "16 * og")
            b += ["    }"]
        if tail:
            b += ["    {"] + body(tail, f"&{pre}nW{i}[0][{16 * nfull}]", f"{16 * nfull}") + ["    }"]
        if last:
            b += ["    int best = 0;",
                  f"    for (int k = 1; k < {n_out}; k++) if ({hname}[k] > {hname}[best]) best = k;   /* esitlikte en kucuk */",
                  "    return best;"]
        n_in, prev = n_out, hname
    b += ["}"]
    return "\n".join(c + b) + "\n"


def gen_float(d, pre):
    D = len(d["input"]["mu"])
    Dp = pad4(D)
    c = [f"/* Otomatik uretildi: gen/gen_klasik_neon.py. {d['task']} {d['net_id']} (float32). */", *PRAGMA,
         f'#include "{pre}neon.h"',
         f"static const float {pre}nmu[{D}] = {{{', '.join(ffmt(v) for v in d['input']['mu'])}}};",
         f"static const float {pre}nsd[{D}] = {{{', '.join(ffmt(v) for v in d['input']['std'])}}};"]
    n_in = D
    for i, L in enumerate(d["layers"]):
        n_out = L["n_out"]
        op, ip = pad4(n_out), pad4(n_in)
        WT = np.zeros((ip, op), np.float32)
        WT[:n_in, :n_out] = np.float32(L["W"]).T
        B = np.zeros(op, np.float32)
        B[:n_out] = np.float32(L["b"])
        c.append(f"static const float {pre}nW{i}[{ip}][{op}] {AL} = {{" +
                 ", ".join("{" + ", ".join(repr(float(v)) + "f" for v in r) + "}" for r in WT) + "};")
        c.append(f"static const float {pre}nB{i}[{op}] {AL} = {{{', '.join(repr(float(v)) + 'f' for v in B)}}};")
        n_in = n_out
    b = [f"int {pre}policy_neon(const float *x)", "{", f"    float h0[{Dp}] {AL};",
         f"    for (int i = 0; i < {D}; i++) h0[i] = (x[i] - {pre}nmu[i]) / {pre}nsd[i];   /* skaler VFP */"]
    b += [f"    h0[{i}] = 0.0f;" for i in range(D, Dp)]
    n_in, prev = D, "h0"
    for i, L in enumerate(d["layers"]):
        n_out = L["n_out"]
        op, ip = pad4(n_out), pad4(n_in)
        last = i == len(d["layers"]) - 1
        hname = f"h{i + 1}"
        b += [f"    float {hname}[{op}] {AL};   /* katman {i}: {n_in} -> {n_out} */"]

        def body(nb, wexpr, oexpr):
            r = [f"            const float *w = {wexpr};"]
            r += [f"            float32x4_t a{q} = vdupq_n_f32(0.0f);" for q in range(nb)]
            for k in range(n_in):   # her biriktirici icin k = 0, 1, ... sirasi (skalerle ayni)
                if k % 2 == 0:
                    r.append(f"            const float32x2_t g{k // 2} = vld1_f32({prev} + {k});")
                r += [f"            a{q} = vmlaq_lane_f32(a{q}, vld1q_f32(w + {k * op + 4 * q}), g{k // 2}, {k % 2});"
                      for q in range(nb)]
            for q in range(nb):
                ob = f"({oexpr} + {4 * q})"
                r.append(f"            a{q} = vaddq_f32(a{q}, vld1q_f32(&{pre}nB{i}[{ob}]));")
                if L["relu"]:
                    r.append(f"            a{q} = vmaxq_f32(a{q}, vdupq_n_f32(0.0f));   /* -0 yerine +0: sonraki katmanda fark yok */")
                r.append(f"            vst1q_f32({hname} + {ob}, a{q});")
            return r
        nblk = op // 4
        nfull, tail = nblk // 4, nblk % 4
        if nfull:
            b += [f"    for (int og = 0; og < {nfull}; og++) {{   /* 4 blok = 16 cikis ayni anda */"]
            b += body(4, f"&{pre}nW{i}[0][16 * og]", "16 * og")
            b += ["    }"]
        if tail:
            b += ["    {"] + body(tail, f"&{pre}nW{i}[0][{16 * nfull}]", f"{16 * nfull}") + ["    }"]
        n_in, prev = n_out, hname
    A = d["layers"][-1]["n_out"]
    b += ["    int best = 0;", f"    for (int k = 1; k < {A}; k++) if ({prev}[k] > {prev}[best]) best = k;   /* esitlikte en kucuk */",
          "    return best;", "}"]
    return "\n".join(c + b) + "\n"


def main(nets=None, out=None, esik=True):
    """nets/out: baska bir kart paketi icin (gen/gen_pb_kart.py); esik=False: neon_esik.h yazilmaz."""
    NETS_, OUT = nets or gk.NETS, out or globals()["OUT"]
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        os.remove(os.path.join(OUT, f))
    inc, fns = [], []
    for i, n in enumerate(NETS_):
        d = json.load(open(f"data/klasik/{n}.json"))
        pre = f"k{i}_"
        src = gen_int(d, pre) if d["bits"] else gen_float(d, pre)
        open(f"{OUT}/{pre}neon.c", "w").write(src)
        open(f"{OUT}/{pre}neon.h", "w").write(f"#ifndef {pre.upper()}NEON_H\n#define {pre.upper()}NEON_H\n"
                                              f"int {pre}policy_neon(const float *x);\n#endif\n")
        inc.append(f'#include "{pre}neon.h"')
        fns.append(f"{pre}policy_neon")
        print(f"{pre}: {gk.NAMES[d['task']]} {d['net_id']} bit {d['bits']}")
    open(f"{OUT}/neon_table.h", "w").write("\n".join([
        "/* Otomatik uretildi: gen/gen_klasik_neon.py. Sira gen/out/klasik/klasik_table.h ile ayni. */",
        "#ifndef NEON_TABLE_H", "#define NEON_TABLE_H", *inc,
        f"static int (*const kn_neon[{len(fns)}])(const float *) = {{{', '.join(fns)}}};", "#endif"]) + "\n")
    if not esik:
        return
    e = ["/* Otomatik uretildi: gen/gen_klasik_neon.py. K = 16 esikleri (data/thresholds_*_k16.json), sozlesme sirasi. */",
         "#ifndef NEON_ESIK_H", "#define NEON_ESIK_H"]
    rows = []
    for t in ("cartpole", "acrobot", "lunarlander"):
        T = np.float32(json.load(open(f"data/thresholds_{t}_k16.json"))["thresholds"])
        e.append(f"static const float esik_{t}[{T.size}] = {{{', '.join(repr(float(v)) + 'f' for v in T.ravel())}}};")
        rows.append(f'    {{"{t}", {T.shape[0]}, esik_{t}}},')
    e += ["typedef struct { const char *task; int D; const float *T; } esik_t;",
          "static const esik_t esikler[3] = {", *rows, "};", "#endif"]
    open(f"{OUT}/neon_esik.h", "w").write("\n".join(e) + "\n")


if __name__ == "__main__":
    main()
