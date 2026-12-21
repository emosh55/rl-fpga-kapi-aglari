"""CartPole kapali dongu (HIL) icin veri: test tohumlarinin (20000-20099, pilot.py ile ayni) baslangic durumlari ve
gymnasium + Python referansiyla oynanan bolum odulleri. Kartta fizik ARM'da (sw/hil_fizik.h), karar FPGA'da kosar.
1. sw/hil_fizik.h'deki adim formulunun Python esi gymnasium'un CartPole adimiyla her adimda bit bit karsilastirilir.
2. Ortalama odul egitimdeki test_R ile ayni olmali (2x128 t8: 476.82).
Surum 3 (2026-11-23): ayrica yeten en kucuk kapi agi (2x32 t3) ve iki klasik dogrusal politika (float, 4 bit; H3) icin
beklenen oduller ve her bolumun SON durumu (yorunge kartta birebir ayni mi diye) yazilir. Surum 4: eylem dizileri de.
Cikti: gen/out/hil/hil_data.h. Kullanim: python gen/gen_hil.py"""
import json, math, os, sys
import numpy as np
import gymnasium as gym
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref

NET = "data/nets/cartpole_G-2x128_k16_tau8_s0.json"
TEST_SEEDS = list(range(20000, 20100))
OUT = "gen/out/hil"


def step_c(s, a, cos=np.cos, sin=np.sin):
    """sw/hil_fizik.h ile ayni islem sirasi (gymnasium CartPoleEnv.step, euler). cos/sin: gen/check_hil_newlib.py icin."""
    g, mc, mp, length, fmag, tau = 9.8, 1.0, 0.1, 0.5, 10.0, 0.02
    tm, pml = mp + mc, mp * length
    x, xd, th, thd = s
    f = fmag if a == 1 else -fmag
    c, sn = cos(th), sin(th)
    temp = (f + pml * (thd * thd) * sn) / tm
    thacc = (g * sn - c * temp) / (length * (4.0 / 3.0 - mp * (c * c) / tm))
    xacc = temp - pml * thacc * c / tm
    x, xd, th, thd = x + tau * xd, xd + tau * xacc, th + tau * thd, thd + tau * thacc
    thr = 12 * 2 * math.pi / 360
    return (x, xd, th, thd), bool(x < -2.4 or x > 2.4 or th < -thr or th > thr)


def klasik_policy(name):
    """gen/out/klasik C kodu (kartta da ayni dosya) ctypes ile; check_klasik_c.py --oyun ile ayni yol."""
    import ctypes, subprocess, tempfile, glob
    import gen_klasik_c as g
    i = g.NETS.index(name)
    src = glob.glob(f"{g.OUT}/{name}_klasik.c")[0]
    so = os.path.join(tempfile.mkdtemp(), "k.so")
    subprocess.run(["gcc", "-O2", "-std=c99", "-ffp-contract=off", "-shared", "-fPIC", "-I", g.OUT, src, "-o", so],
                   check=True)
    f = getattr(ctypes.CDLL(so), f"k{i}_policy_from_obs")
    f.restype, f.argtypes = ctypes.c_int, [ctypes.POINTER(ctypes.c_float)]
    return lambda o: f(np.ascontiguousarray(o, dtype=np.float32).ctypes.data_as(ctypes.POINTER(ctypes.c_float)))


# (C son eki, aciklama, karar fonksiyonu yapici, beklenen test_R dosyasi). Ilki surum 1-2'deki ag (adlar degismedi).
def policies():
    gate = lambda path: (lambda net: (lambda o: int(ref.act(net, o[None])[0])))(ref.load_net(path))
    return [("", NET, lambda: gate(NET), "results/pilot_cartpole_G-2x128_k16_tau8_s0.json"),
            ("_2x32", "data/nets/cartpole_G-2x32_k16_tau3_s0.json",
             lambda: gate("data/nets/cartpole_G-2x32_k16_tau3_s0.json"), "results/pilot_cartpole_G-2x32_k16_tau3_s0.json"),
            ("_lin0", "cartpole_K-lin_b0_s0 (float)", lambda: klasik_policy("cartpole_K-lin_b0_s0"),
             "results/klasik_cartpole_K-lin_b0_s0.json"),
            ("_lin4", "cartpole_K-lin_b4_s0 (4 bit)", lambda: klasik_policy("cartpole_K-lin_b4_s0"),
             "results/klasik_cartpole_K-lin_b4_s0.json")]


def play(act):
    init, R, fin, acts, n_step, n_bad = [], [], [], [], 0, 0
    for s in TEST_SEEDS:
        env = gym.make("CartPole-v1")
        obs, _ = env.reset(seed=s)
        st = tuple(float(v) for v in env.unwrapped.state)
        init.append(st)
        tot, done, ea = 0, False, []
        while not done:
            a = act(obs)
            ea.append(int(a))
            obs, r, term, trunc, _ = env.step(a)
            st, term_c = step_c(st, a)
            n_step += 1
            n_bad += (tuple(float(v) for v in env.unwrapped.state) != st) or (term_c != term)
            tot += int(r)
            done = term or trunc
        R.append(tot)
        fin.append(st)
        acts.append(ea)
    return init, R, fin, acts, n_step, n_bad


def main():
    h = ["/* Otomatik uretildi: gen/gen_hil.py. Elle degistirmeyin. */", "#ifndef HIL_DATA_H", "#define HIL_DATA_H",
         "#include <stdint.h>", f"#define HIL_N {len(TEST_SEEDS)}"]
    init0 = None
    for suf, ad, mk, res in policies():
        want = json.load(open(res))["test_R"]
        init, R, fin, acts, n_step, n_bad = play(mk())
        mean = float(np.mean(R))
        print(f"{ad}: {len(R)} bolum, {n_step} adim; fizik esi gymnasium'dan farkli adim: {n_bad}; ortalama odul "
              f"{mean:.2f} (egitimdeki test_R {want:.2f})")
        assert n_bad == 0, "hil_fizik.h formulu gymnasium ile birebir degil"
        assert abs(mean - want) < 0.005, "referans oyun egitimdeki test_R'yi vermedi"
        U = suf.upper()
        if init0 is None:
            init0 = init
            h += [f'#define HIL_NET_ID "{ref.load_net(NET)["net_id"]}"',
                  f"#define HIL_TEST_R_X100 {round(mean * 100)}   /* ortalama odul x 100 */",
                  "/* gymnasium reset(seed) sonrasi durum (x, x_dot, theta, theta_dot), double, onaltilik (birebir) */",
                  f"static const double hil_s0[{len(R)}][4] = {{"]
            h += ["    {" + ", ".join(float(v).hex() for v in st) + "}," for st in init]
            h += ["};"]
        else:
            assert init == init0
            h += [f"#define HIL_TEST_R_X100{U} {round(mean * 100)}   /* {ad} */"]
        h += [f"static const uint16_t hil_R{suf}[{len(R)}] = {{{', '.join(map(str, R))}}};",
              f"/* {ad}: bolum sonundaki durum (gymnasium env.unwrapped.state), yorunge birebir mi diye */",
              f"static const double hil_sT{suf}[{len(R)}][4] = {{"]
        h += ["    {" + ", ".join(float(v).hex() for v in st) + "}," for st in fin]
        h += ["};", f"/* {ad}: eylem dizisi, adim t -> bayt t/8, bit t%8 (500 adim = 63 bayt) */",
              f"static const uint8_t hil_A{suf}[{len(R)}][63] = {{"]
        for ea in acts:
            b = [0] * 63
            for t, a in enumerate(ea):
                b[t // 8] |= a << (t % 8)
            h += ["    {" + ",".join(map(str, b)) + "},"]
        h += ["};"]
    h += ["#endif"]
    os.makedirs(OUT, exist_ok=True)
    open(f"{OUT}/hil_data.h", "w").write("\n".join(h) + "\n")
    print(f"{OUT}/hil_data.h yazildi")


if __name__ == "__main__":
    main()
