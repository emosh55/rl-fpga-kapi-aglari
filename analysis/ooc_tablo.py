"""OOC kaynak tablosu (hw/sentez_ooc.tcl ciktisi) + ag bilgisi: kullanilan kapi, giris kelimesi W, test puani.
Girdi: Vivado'nun yazdigi ooc_kaynak.csv (etiket,lut,ff,lutram,wns_ns,sure_s). Etiketler gen/gen_vhdl.tag_of ile
data/nets/*_s0.json'a eslenir; puanlar results/pilot_<gorev>_<net_id kok>_s[0-4].json'dan (tam olarak 5 tohum).
Cikti: markdown tablo (stdout) + kapi basina LUT dogrusu (gorev basina en kucuk kareler).
Kullanim: python analysis/ooc_tablo.py results/ooc_kaynak_2026-11-23.csv"""
import csv, glob, json, os, re, sys
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "gen"))
import ref, gen_c, gen_vhdl

DEV_LUT, DEV_FF = 17600, 35200   # xc7z010: 17.600 LUT, 35.200 FF
GOREV = {"cp": "CartPole", "ac": "Acrobot", "ll": "LunarLander"}


def nets_by_tag():
    out = {}
    for p in sorted(glob.glob(os.path.join(ROOT, "data/nets/*_s0.json"))):
        net = ref.load_net(p)
        if not net["net_id"].startswith("G-"):
            continue
        out[gen_vhdl.tag_of(net)] = (p, net)
    return out


def scores(p):
    """Ayni gorev + net_id kokunun 5 tohumu (s0..s4, ek sonek yok): test_norm listesi."""
    base = os.path.basename(p)[:-len("_s0.json")]
    rx = re.compile(re.escape("pilot_" + base) + r"_s[0-4]\.json$")
    fs = sorted(f for f in glob.glob(os.path.join(ROOT, "results", f"pilot_{base}_s*.json"))
                if rx.search(os.path.basename(f)))
    return [json.load(open(f))["test_norm"] for f in fs]


def main():
    rows = list(csv.DictReader(open(sys.argv[1])))
    nets = nets_by_tag()
    tab = []
    for r in rows:
        p, net = nets[r["etiket"]]
        used = gen_c.used_sets(net)
        g_used = sum(len(x) for x in used[1:])
        g_tot = sum(len(l) for l in net["_L"])
        sc = scores(p)
        tab.append(dict(etiket=r["etiket"], gorev=r["etiket"][:2], W=ref.n_words(net), A=net["output"]["num_actions"],
                        bits=len(used[0]), g_used=g_used, g_tot=g_tot, lut=int(r["lut"]), ff=int(r["ff"]),
                        lutram=r["lutram"] or "-", wns=r["wns_ns"], s=int(r["sure_s"]),
                        n=len(sc), mean=float(np.mean(sc)) if sc else float("nan"),
                        gecti=sum(x >= 0.90 for x in sc)))
    tab.sort(key=lambda t: (list(GOREV).index(t["gorev"]), t["g_used"]))
    print("| Gorev | Ag | W | Kullanilan giris biti | Kullanilan kapi | LUT | FF | LUTRAM | WNS (ns) | LUT/kapi | "
          "LUT % | Test norm (5 tohum ort.) | >=0.90 |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for t in tab:
        print(f"| {GOREV[t['gorev']]} | {t['etiket']} | {t['W']} | {t['bits']} | {t['g_used']} / {t['g_tot']} | "
              f"{t['lut']} | {t['ff']} | {t['lutram']} | {t['wns']} | {t['lut'] / t['g_used']:.2f} | "
              f"{100 * t['lut'] / DEV_LUT:.1f} | {t['mean']:.3f} | {t['gecti']}/{t['n']} |")
    print()
    for g in GOREV:
        T = [t for t in tab if t["gorev"] == g]
        if len(T) < 2:
            continue
        x = np.array([t["g_used"] for t in T], float)
        for k in ("lut", "ff"):
            y = np.array([t[k] for t in T], float)
            b, a = np.polyfit(x, y, 1)
            res = y - (a + b * x)
            print(f"{GOREV[g]} {k.upper()} = {a:.1f} + {b:.3f} x kapi (n={len(T)}, en buyuk sapma {np.abs(res).max():.0f})")
    print(f"\nToplam (21 IP tek tek): LUT {sum(t['lut'] for t in tab)}, FF {sum(t['ff'] for t in tab)}; "
          f"en buyuk IP {max(tab, key=lambda t: t['lut'])['etiket']} = "
          f"{100 * max(t['lut'] for t in tab) / DEV_LUT:.1f}% LUT; en kotu WNS {min(float(t['wns']) for t in tab):.3f} ns")


if __name__ == "__main__":
    main()
