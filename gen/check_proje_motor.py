"""demo/proje/motor.js denetimi (Node ile): tarayicidaki aglar ve fizik repodaki referansla ayni mi?
  python gen/check_proje_motor.py
1. Eylemler: analysis/proje_gorsel_veri.py'nin denetim.json'undaki 2000 gozlem x 6 ag, Python eylemiyle BIT BIT ayni olmali.
2. Bolumler: CartPole ve Acrobot gymnasium ortamiyla (ayni baslangic durumlari, ayni ag) bolum odulu; Pendubot yarisma
   benzetimi (x0 = 0, nominal, 100 Hz; 500 Hz; 500 Hz + 8 ms) pendubot_hiz.benzet2 ile son durum ve basari.
   Fizikte JS Math.cos/sin ile glibc son bitte ayrilabilir; kaotik bolumlerde kucuk fark beklenir, rapor edilir."""
import json, os, subprocess, sys, tempfile
import numpy as np

KOK = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
os.chdir(KOK)
sys.path[:0] = ["gen", "train"]
import gymnasium as gym
import ref, gen_klasik_c as gkc

V = json.load(open("demo/proje/veri.json"))
N_BOLUM = 20


def pol(ad):
    if ad.endswith("kapi"):
        n = ref.load_net({"cp_kapi": "data/nets/cartpole_G-2x32_k16_tau3_s0.json",
                          "ac_kapi": "data/nets/acrobot_G-2x48_k16_tau3_s0.json"}[ad])
        return lambda X: ref.act(n, X)
    d = json.load(open({"cp_lin": "data/klasik/cartpole_K-lin_b4_s0.json", "ac_lin": "data/klasik/acrobot_K-lin_b4_s0.json",
                        "pb_64": "data/klasik/pendubot_t6r_K-64_b8_m_s0.json",
                        "pb_6432": "data/klasik/pendubot_t6r_K-64x32_b8_m_s0.json"}[ad]))
    P = gkc.plan(d)
    return lambda X: np.argmax(gkc.forward_int(P, gkc.quant_input(d, np.asarray(X, np.float32))), 1)


def gym_bolumler(gorev, ad, n):
    env = gym.make(gorev)
    p = pol(ad)
    out = []
    for i in range(n):
        o, _ = env.reset(seed=20000 + i)
        s0 = [float(v) for v in env.unwrapped.state]
        R, bitti = 0.0, False
        while not bitti:
            o, r, term, trunc, _ = env.step(int(p(o[None])[0]))
            R += r
            bitti = term or trunc
        out.append(dict(s0=s0, R=R))
    return out


def main():
    beklenen = {"cp_kapi": gym_bolumler("CartPole-v1", "cp_kapi", N_BOLUM), "cp_lin": gym_bolumler("CartPole-v1", "cp_lin", N_BOLUM),
                "ac_kapi": gym_bolumler("Acrobot-v1", "ac_kapi", N_BOLUM), "ac_lin": gym_bolumler("Acrobot-v1", "ac_lin", N_BOLUM)}
    import pendubot_saglam as ps, pendubot_hiz as ph
    P0 = ps.parametreler()
    B = [dict(ps.bolumler(P0)[0], p=P0, olcut="nominal", deger="")]
    for ad in ("pb_64", "pb_6432"):
        for ayar, (k, ek) in {"100": (5, 0), "500": (1, 0), "500+8": (1, 4)}.items():
            xf = ph.benzet2(B, pol(ad), k, ek)
            xf = xf[0] if isinstance(xf, tuple) else xf
            beklenen[f"{ad}|{ayar}"] = dict(xf=[float(v) for v in xf[0]], ok=bool(ps.basari(xf)[0]), k=k, ek=ek)
    d = tempfile.mkdtemp()
    json.dump(beklenen, open(os.path.join(d, "bek.json"), "w"))
    js = r"""
const fs = require('fs'); require(process.cwd() + '/demo/proje/motor.js'); const M = globalThis.Motor;
const V = JSON.parse(fs.readFileSync('demo/proje/veri.json')); const D = JSON.parse(fs.readFileSync('demo/proje/denetim.json'));
const B = JSON.parse(fs.readFileSync(process.argv[2]));
const out = {eylem: {}, bolum: {}};
for (const ad of Object.keys(D)) { let ok = 0; D[ad].X.forEach((x, i) => { if (M.ileri(V.ag[ad], x).eylem === D[ad].a[i]) ok++; }); out.eylem[ad] = [ok, D[ad].X.length]; }
for (const ad of ['cp_kapi', 'cp_lin', 'ac_kapi', 'ac_lin']) {
  const cp = ad.startsWith('cp'); const R = [];
  for (const b of B[ad]) { let s = b.s0.slice(), t = 0, r = 0;
    while (true) { const o = cp ? M.cpGozlem(s) : M.acGozlem(s); const a = M.ileri(V.ag[ad], o).eylem;
      const n = cp ? M.cpAdim(s, a) : M.acAdim(s, a); s = n.s; t++; r += cp ? 1 : (n.bitti ? 0 : -1);
      if (n.bitti || t >= (cp ? 500 : 500)) break; }
    R.push(r); }
  out.bolum[ad] = R; }
for (const k of Object.keys(B).filter(k => k.includes('|'))) { const [ad, ayar] = k.split('|'); const b = B[k];
  const d = new M.PbDongu(V.ag[ad], V.pb_par, b.k, b.ek); for (let i = 0; i < 5000; i++) d.adim(0);
  out.bolum[k] = {xf: d.x, ok: M.pbBasari(d.x)}; }
console.log(JSON.stringify(out));
"""
    open(os.path.join(d, "t.js"), "w").write(js)
    r = subprocess.run(["node", os.path.join(d, "t.js"), os.path.join(d, "bek.json")], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr)
    O = json.loads(r.stdout)
    hepsi = True
    for ad, (ok, n) in O["eylem"].items():
        print(f"eylem {ad:8s}: {ok}/{n} ayni")
        hepsi &= ok == n
    for ad in ("cp_kapi", "cp_lin", "ac_kapi", "ac_lin"):
        py = [b["R"] for b in beklenen[ad]]
        js_ = O["bolum"][ad]
        ayni = sum(abs(a - b) < 1e-9 for a, b in zip(py, js_))
        print(f"bolum {ad:8s}: odul Python ort {np.mean(py):7.2f}, JS ort {np.mean(js_):7.2f}; {ayni}/{len(py)} bolumde ayni")
    for k in [k for k in beklenen if "|" in k]:
        b, o = beklenen[k], O["bolum"][k]
        fark = np.max(np.abs(np.array(b["xf"]) - np.array(o["xf"])))
        print(f"pendubot {k:12s}: basari Python {b['ok']}, JS {o['ok']}; son durum en buyuk fark {fark:.2e}")
    print("SONUC", "GECTI (eylemler bit bit ayni)" if hepsi else "KALDI")


if __name__ == "__main__":
    main()
