"""HIL son bit farki dogrulamasi (docs/hil_sonuc.md): kartta 300 politika-bolumunden 3'u Python'dan farkli bir son
durumla bitti. Hipotez: fark kararlardan degil, fizikteki cos/sin'den geliyor (kartta newlib = fdlibm, Python'da numpy).

Yontem: newlib'in k_sin.c ve k_cos.c dosyalari indirilir (GitHub aynasi mirror/newlib-cygwin, master; sha256 yazilir)
ve gcc ile derlenir. |theta| < 0.21 < pi/4 oldugundan newlib'in sin(x) = __kernel_sin(x, 0, 0) ve
cos(x) = __kernel_cos(x, 0) olur (s_sin.c / s_cos.c, ix <= 0x3fe921fb dali). CartPole fizigi (gen_hil.step_c, ayni
islem sirasi) bu cos/sin ile, ayni dort politikayla (gen_hil.policies) 100 test bolumunde yeniden oynanir.
Hipotez dogruysa:
  - kartin onaltilik yazdigi 3 son durum (results/hil_cartpole_2026-11-23_surum3_4.txt, surum 4) birebir cikar,
  - diger 397 politika-bolumunde son durum Python'daki (gen/out/hil/hil_data.h) ile ayni cikar (kart oyle dedi).
--libm numpy: ayni duzenegi numpy cos/sin ile kosar; 400/400 Python ile ayni cikmali (duzenegin kendi denemesi).
--kaynak KLASOR: indirmek yerine bu klasordeki k_sin.c ve k_cos.c kullanilir.
Kullanim: python gen/check_hil_newlib.py [--libm numpy] [--kaynak KLASOR]"""
import argparse, ctypes, hashlib, os, re, subprocess, sys, tempfile, urllib.request
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_hil

URL = "https://raw.githubusercontent.com/mirror/newlib-cygwin/master/newlib/libm/math/"
KART = "results/hil_cartpole_2026-11-23_surum3_4.txt"
# kartin yazdigi mod adi -> hil_data.h son eki (yalnizca eylemleri kaydeden modlar; digerleri bunlarla bit bit ayni)
MOD = {"FPGA": "", "ARM_2x32": "_2x32", "lin_f32": "_lin0", "lin_b4": "_lin4"}
FDLIBM_H = r"""#include <stdint.h>
#include <string.h>
typedef int32_t __int32_t;
typedef uint32_t __uint32_t;
#define GET_HIGH_WORD(i, d) do { double _d = (d); uint64_t _u; memcpy(&_u, &_d, 8); (i) = (__int32_t)(_u >> 32); } while (0)
#define INSERT_WORDS(d, hi, lo) do { uint64_t _u = ((uint64_t)(uint32_t)(hi) << 32) | (uint32_t)(lo); \
    memcpy(&(d), &_u, 8); } while (0)
double __kernel_sin(double x, double y, int iy);
double __kernel_cos(double x, double y);
"""
SARMAL_C = r"""#include "fdlibm.h"
/* newlib s_sin.c / s_cos.c: |x| <= pi/4 dali (ix <= 0x3fe921fb), z = 0.0. Disinda NaN (CartPole'da olmaz). */
double nl_sin(double x) { __int32_t ix; GET_HIGH_WORD(ix, x); ix &= 0x7fffffff;
    return ix <= 0x3fe921fb ? __kernel_sin(x, 0.0, 0) : __builtin_nan(""); }
double nl_cos(double x) { __int32_t ix; GET_HIGH_WORD(ix, x); ix &= 0x7fffffff;
    return ix <= 0x3fe921fb ? __kernel_cos(x, 0.0) : __builtin_nan(""); }
"""


def newlib_libm(kaynak):
    d = tempfile.mkdtemp()
    for f in ("k_sin.c", "k_cos.c"):
        if kaynak:
            data = open(os.path.join(kaynak, f), "rb").read()
        else:
            data = urllib.request.urlopen(URL + f, timeout=30).read()
        open(os.path.join(d, f), "wb").write(data)
        print(f"  {f}: {len(data)} bayt, sha256 {hashlib.sha256(data).hexdigest()[:16]}...")
    open(os.path.join(d, "fdlibm.h"), "w").write(FDLIBM_H)
    open(os.path.join(d, "sarmal.c"), "w").write(SARMAL_C)
    so = os.path.join(d, "nl.so")
    subprocess.run(["gcc", "-O2", "-ffp-contract=off", "-fPIC", "-shared", "-w", "-I", d,
                    *[os.path.join(d, f) for f in ("k_sin.c", "k_cos.c", "sarmal.c")], "-o", so, "-lm"], check=True)
    lib = ctypes.CDLL(so)
    for fn in (lib.nl_sin, lib.nl_cos):
        fn.restype, fn.argtypes = ctypes.c_double, [ctypes.c_double]
    return lib.nl_cos, lib.nl_sin


def hil_data():
    """gen/out/hil/hil_data.h: hil_s0 ve her politika icin hil_sT (onaltilik double)."""
    h = open(f"{gen_hil.OUT}/hil_data.h").read()

    def tablo(ad):
        i = h.index(f"static const double {ad}[")
        body = h[h.index("{", i) + 1:h.index("};", i)]
        return [tuple(float.fromhex(v) for v in r.split(",")) for r in re.findall(r"\{([^}]*)\}", body)]
    return tablo("hil_s0"), {suf: tablo(f"hil_sT{suf}") for suf in MOD.values()}


def kart_hex():
    """Surum 4 ciktisindaki 'kart son durumu' satirlari: {(son ek, bolum): (x, xd, th, thd)}."""
    out, s4 = {}, False
    for line in open(KART):
        s4 |= line.startswith("hil_cartpole surum 4")
        m = re.match(r"\s+(\S+): bolum (\d+) .*kart son durumu((?: [0-9a-f]{16}){4})", line)
        if s4 and m and m[1] in MOD:
            out[(MOD[m[1]], int(m[2]))] = tuple(np.frombuffer(bytes.fromhex(w), ">f8")[0].item() for w in m[3].split())
    return out


def play(act, s0, cos, sin):
    fin = []
    for st in s0:
        for t in range(500):
            a = act(np.array(st, dtype=np.float32))
            st, term = gen_hil.step_c(st, a, cos, sin)
            if term:
                break
        fin.append(tuple(float(v) for v in st))
    return fin


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--libm", choices=["newlib", "numpy"], default="newlib")
    p.add_argument("--kaynak", default="")
    a = p.parse_args()
    print(f"libm: {a.libm}")
    cos, sin = (np.cos, np.sin) if a.libm == "numpy" else newlib_libm(a.kaynak)
    s0, sT = hil_data()
    kart = kart_hex()
    print(f"kartin farkli bildirdigi bolumler (son ek, bolum): {sorted(kart)}")
    assert len(kart) == 3, f"{KART} icinden 3 kart son durumu okunmaliydi, {len(kart)} okundu"
    n_py = n_kart = n_tum = 0
    for suf, ad, mk, _ in gen_hil.policies():
        fin = play(mk(), s0, cos, sin)
        py = [i for i in range(len(s0)) if fin[i] == sT[suf][i]]
        kb = [i for (s, i) in kart if s == suf]
        k_ok = [i for i in kb if fin[i] == kart[(suf, i)]]
        beklenen_py = [i for i in range(len(s0)) if i not in kb]
        tum = sorted(py) == beklenen_py and k_ok == kb
        n_py += len(py)
        n_kart += len(k_ok)
        n_tum += tum
        print(f"{ad}: Python (numpy) ile ayni son durum {len(py)}/{len(s0)}; kartin farkli bildirdigi {len(kb)} "
              f"bolumden onaltiligi birebir tutan {len(k_ok)} {kb}; karttaki 100 bolumun hepsi tutuyor: "
              f"{'EVET' if tum else 'HAYIR'}")
    if a.libm == "numpy":
        ok = n_py == 4 * len(s0)
        print(f"SONUC (duzenek denemesi): numpy ile {n_py}/{4 * len(s0)} son durum Python ile ayni -> "
              f"{'GECTI' if ok else 'KALDI'}")
    else:
        ok = n_tum == 4
        print(f"SONUC: newlib cos/sin ile kartin {len(kart)} farkli son durumundan {n_kart} tanesi birebir uretildi; "
              f"400 bolumun hepsi kartla ayni: {'EVET -> fark libm kaynakli, DOGRULANDI' if ok else 'HAYIR -> DOGRULANAMADI'}")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
