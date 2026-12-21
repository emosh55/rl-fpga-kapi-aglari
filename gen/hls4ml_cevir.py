"""H3 2. adim, 1. kisim: klasik ogrenci aglarini (data/klasik/*.json) hls4ml HLS projelerine cevirir ve C benzetiminde
(g++ ile derlenen hls4ml modeli) bit bit denetler. Vivado/Vitis gerekmez; sentez ayrica laptopta yapilir.
Turler train/klasik.py ile birebir (sozlesme madde 6):
  giris  ap_fixed<8,3>  (ARM'da (x - mu) / std, * 32, floor(+0.5), [-128, 127]: IP'ye nicemli tamsayi gider)
  agirlik ap_fixed<b,Iw> (JSON w_type), sapma ap_fixed<16,6>, birikec ap_fixed<32,16> (tam, ara yuvarlama yok)
  gizli  ReLU, sonra ap_ufixed<b,Ia,AP_RND,AP_SAT> (JSON a_type);  cikis puanlari ap_fixed<32,16>, argmax ARM'da / sarmalayicida
hls4ml: Vitis arka ucu, io_parallel, Latency stratejisi, ReuseFactor 1, xc7z010clg400-1, 10 ns.
Cesit (--cesit, katman basina strateji + ReuseFactor, Pendubot 960 MAC gibi sigmayan aglar icin): "R12-R16" = 1. katman
Resource RF 12, 2. katman Resource RF 16; "L1-R16" = 1. katman Latency RF 1. Kisa ada eklenir: pb_64_r12r16.
Denetim: her ag icin 10000 rastgele gozlemde (esik araliginin %10 disina tasan) hls4ml puanlari = tamsayi basvurusu
(gen_klasik_c.forward_int; kartta 200 altin gozlemle dogrulanmis C koduyla ayni) birebir. Float aglar (b0) cevrilmez.
Kurulum (GPU makinesi, ayri ortam): conda create -n hls4ml python=3.11 -y && conda activate hls4ml &&
  pip install hls4ml==1.3.0 quantizers==1.2.2 torch numpy   (quantizers 2.0.0 hls4ml 1.3.0'i bozuyor)
Kullanim: python gen/hls4ml_cevir.py [--ag cartpole_K-lin_b4_s0 ...] [--out gen/out/hls4ml] [--proje auto]"""
import argparse, json, os, re, sys, time
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gen_klasik_c as gk

ACC = "ap_fixed<32,16>"
IN_T = "ap_fixed<8,3>"
VARSAYILAN = [n for n in gk.NETS if "_b0_" not in n]


KISA = {"cartpole": "cp", "acrobot": "ac", "lunarlander": "ll", "pendubot_t6": "pb"}


def cesit_coz(c):
    """"R12-R16" -> [("Resource", 12), ("Resource", 16)]; None -> None (her katman Latency RF 1).
    Sondaki "-D" (ya da yalniz "D") strateji degil, dar tur isaretidir (dar_mi); burada atlanir."""
    if not c:
        return None
    ks = [k for k in c.split("-") if re.fullmatch(r"[RLrl]\d+", k)]
    if not ks:
        return None
    return [({"R": "Resource", "L": "Latency"}[k[0].upper()], int(k[1:])) for k in ks]


def dar_mi(c):
    """"R24-R32-D" / "D": birikec ve ara katman cikisi tam gereken genislikte (dar_turler)."""
    return bool(c) and "D" in [k.upper() for k in c.split("-")]


def saat_ns(c):
    """"R12-R16-D-T7": HLS'e hedef saat 7 ns (daha cok boru hatti asamasi); kart yine 100 MHz. Varsayilan 10."""
    for k in (c or "").split("-"):
        if re.fullmatch(r"[Tt]\d+", k):
            return int(k[1:])
    return 10


def dar_turler(d):
    """Her Dense katmani icin birikecin en buyuk mutlak degerinden (girdi |q| <= 128, gizli <= amax) tam yeten
    ap_fixed. Kismi toplamlar da bu sinirin altinda (mutlak degerler toplami), yani sonuc birebir ayni kalir.
    Pendubot 64 b8: ap_fixed<16,6> ve ap_fixed<22,12> (varsayilan ap_fixed<32,16>)."""
    P = gk.plan(d)
    hmax = np.full(len(d["input"]["mu"]), 128)
    tur = []
    for p in P:
        b = int(((np.abs(p["W"]) @ hmax) * (1 << p["sh_acc"]) + np.abs(p["B"]) * (1 << p["sh_b"])).max())
        w = b.bit_length() + 1
        tur.append(f"ap_fixed<{w},{w - p['F']}>")
        hmax = np.full(p["W"].shape[0], p.get("amax", 0))
    return tur


def kisa_ad(n, cesit=None):
    """cartpole_K-lin_b4_s0 -> cp_lin4, lunarlander_K-64x64_b8_s0 -> ll_64x64, pendubot_t6_K-64_b8_m_s0 + R12-R16 ->
    pb_64_r12r16 (Windows yol siniri icin kisa)."""
    t, h = re.match(r"(\w+?)_K-(.+)_s0$", n).groups()
    yapi, b = h.rsplit("_b", 1)
    b = b.split("_")[0]                       # "8_m" -> "8" (--olcek max ayni giris turu)
    ad = f"{KISA[t]}_{'lin' + b if yapi == 'lin' else yapi}"
    return ad + ("_" + cesit.replace("-", "").lower() if cesit else "")


def proje_adi(n, proje, cesit=None):
    """--proje auto: her aga ayri ust modul adi (hk_cp_lin4), boylece birden cok cekirdek ayni Vivado projesine girer."""
    return f"hk_{kisa_ad(n, cesit)}" if proje == "auto" else proje


def model_of(d):
    import torch
    layers = []
    for L in d["layers"]:
        lin = torch.nn.Linear(L["n_in"], L["n_out"])
        lin.weight.data = torch.tensor(np.asarray(L["W"], np.float64), dtype=torch.float32)
        lin.bias.data = torch.tensor(np.asarray(L["b"], np.float64), dtype=torch.float32)
        layers.append(lin)
        if L["relu"]:
            layers.append(torch.nn.ReLU())
    return torch.nn.Sequential(*layers).eval()


def with_mode(t, rnd="AP_RND", sat="AP_SAT"):
    return t[:-1] + f",{rnd},{sat}>"


def convert(d, outdir, proje="klasik", cesit=None):
    import hls4ml
    m = model_of(d)
    D = len(d["input"]["mu"])
    assert d["input"]["type"] == IN_T, f"{d['net_id']}: giris turu {d['input']['type']}, bu donusturucu yalnizca {IN_T}"
    cfg = hls4ml.utils.config_from_pytorch_model(m, input_shape=(D,), granularity="name", backend="Vitis",
                                                 default_precision=ACC)
    ln = cfg["LayerName"]
    names = [k for k in ln if k != "input_1"]
    ln["input_1"]["Precision"]["result"] = IN_T
    ks = cesit_coz(cesit)
    assert ks is None or len(ks) == len(d["layers"]), f"{d['net_id']}: cesit {cesit} katman sayisi {len(d['layers'])} degil"
    dar = dar_turler(d) if dar_mi(cesit) else None
    li = 0
    for k in names:
        p = ln[k]["Precision"]
        if "weight" in p:          # Dense
            L = d["layers"][li]
            p.update(weight=L["w_type"], bias=L["b_type"], accum=ACC, result=ACC)
            if dar:                # son katmanin cikisi 32 bit kalir (kart kabugu ham puani ap_fixed<32,16> okur)
                p["accum"] = dar[li]
                if li < len(d["layers"]) - 1:
                    p["result"] = dar[li]
            st, rf = ks[li] if ks else ("Latency", 1)
            ln[k]["Strategy"], ln[k]["ReuseFactor"] = st, rf
            li += 1
        else:                      # ReLU
            p["result"] = with_mode(d["layers"][li - 1]["a_type"])
            ln[k]["ReuseFactor"] = 1
    cfg["Model"]["Strategy"] = "Latency"
    cfg["Model"]["ReuseFactor"] = 1
    hm = hls4ml.converters.convert_from_pytorch_model(
        m, hls_config=cfg, output_dir=outdir, project_name=proje, backend="Vitis", part="xc7z010clg400-1",
        clock_period=saat_ns(cesit), io_type="io_parallel")
    hm.compile()
    return hm


def rand_obs(d, n_rand, rng):
    name = gk.NAMES[d["task"]]
    T = np.asarray(json.load(open(f"data/thresholds_{name}_k16.json"))["thresholds"], dtype=np.float32)
    lo, hi = T[:, 0], T[:, -1]
    X = (lo - 0.1 * (hi - lo) + 1.2 * (hi - lo) * rng.random((n_rand, len(lo)))).astype(np.float32)
    return X


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ag", nargs="*", default=VARSAYILAN)
    ap.add_argument("--out", default="gen/out/hls4ml")
    ap.add_argument("--n", type=int, default=10000)
    ap.add_argument("--proje", default="klasik", help="HLS ust modul adi; 'auto' = hk_<kisa ad> (kart IP'leri icin)")
    ap.add_argument("--cesit", nargs="*", default=[None], help="katman basina strateji+RF, ornek R12-R16 L1-R16 ('' = varsayilan)")
    a = ap.parse_args()
    rng = np.random.default_rng(1)
    toplam_hata = 0
    for n, c in [(n, c or None) for n in a.ag for c in a.cesit]:
        d = json.load(open(f"data/klasik/{n}.json"))
        assert d["bits"], f"{n}: float ag cevrilmez"
        t0 = time.time()
        hm = convert(d, os.path.join(a.out, n + ("_" + c if c else "")), proje_adi(n, a.proje, c), c)
        X = rand_obs(d, a.n, rng)
        q = gk.quant_input(d, X)                              # tamsayi, kesir 5
        P = gk.plan(d)
        ref = gk.forward_int(P, q) / 2.0 ** P[-1]["F"]       # gercek deger puanlar
        out = np.asarray(hm.predict(np.ascontiguousarray((q / 32.0).astype(np.float64)))).reshape(len(X), -1)
        fark_puan = int((np.abs(out - ref) > 0).any(1).sum())
        fark_eylem = int((np.argmax(out, 1) != np.argmax(ref, 1)).sum())
        toplam_hata += fark_puan
        print(f"{n}{' ' + c if c else ''}: {len(X)} gozlem, puan farki {fark_puan}, eylem farki {fark_eylem} -> "
              f"{'GECTI' if fark_puan == 0 else 'KALDI'} ({time.time() - t0:.0f} s)", flush=True)
    print(f"SONUC: {'GECTI' if toplam_hata == 0 else 'KALDI'} ({len(a.ag)} ag)")
    sys.exit(0 if toplam_hata == 0 else 1)


if __name__ == "__main__":
    main()
