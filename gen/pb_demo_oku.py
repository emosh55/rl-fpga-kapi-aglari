"""sw/pb_demo.c ciktisini okur (kart kaydi ya da bilgisayar kosusu).
oku(metin) -> dict: ns, n_itme, nkare, kayit, kosu {(senaryo, pol): dict(basari, capraz, xf (4,) float64,
kod (nkare, 2) uint16)}, ozet (OZET satirlari), csv (sure olcumleri), hatalar (bozuk / eksik satirlar).
acikod(q): C'deki acikod ile ayni 12 bitlik kod (floor(q 4096 / (2 pi) + 0.5) mod 4096)."""
import math, struct
import numpy as np

K = 4096.0 / (2.0 * math.pi)


def acikod(q):
    return (np.floor(np.asarray(q, dtype=np.float64) * K + 0.5).astype(np.int64) & 0xFFF).astype(np.uint16)


def kod_aci(k):
    """12 bitlik kod -> aci, [-pi, pi)."""
    k = np.asarray(k, dtype=np.int64)
    return np.where(k >= 2048, k - 4096, k) * (2.0 * math.pi / 4096.0)


def _d(h):
    return struct.unpack(">d", bytes.fromhex(h))[0]


def oku(metin):
    S = [l.strip() for l in metin.replace("\r", "").split("\n")]
    out = dict(kosu={}, ozet=[], csv={}, hatalar=[], satirlar=[l for l in S if l and l[:2] not in ("E,", "F,")])
    bas = [l for l in S if l.startswith("PBD_BASLA,")]
    if not bas:
        out["hatalar"].append("PBD_BASLA yok")
        return out
    _, ns, ni, nk, ky = bas[-1].split(",")
    out.update(ns=int(ns), n_itme=int(ni), nkare=int(nk), kayit=int(ky))
    nk = int(nk)
    parca = {}
    csv_ac = False
    for no, l in enumerate(S):
        try:
            if l.startswith("E,"):
                p = l.split(",")
                assert len(p) == 9 and all(len(h) == 16 for h in p[5:]), "E alan sayisi"
                e, pol = int(p[1]), int(p[2])
                out["kosu"][(e, pol)] = dict(basari=int(p[3]), capraz=int(p[4]), xf=np.array([_d(h) for h in p[5:]]))
            elif l.startswith("F,"):
                p = l.split(",")
                assert len(p) == 6, "F alan sayisi"
                e, pol, c, h, top = int(p[1]), int(p[2]), int(p[3]), p[4], int(p[5], 16)
                assert len(h) % 6 == 0, "F uzunluk"
                v = [int(h[i:i + 3], 16) for i in range(0, len(h), 3)]
                assert (sum(v) + e + pol + c) & 0xFFFF == top, "F toplam"
                parca[(e, pol, c)] = v
            elif l.startswith("OZET,"):
                out["ozet"].append(l.split(","))
            elif l == "CSV_BASLA":
                csv_ac = True
            elif l == "CSV_BITTI":
                csv_ac = False
            elif csv_ac and "," in l and not l.startswith("olcum"):
                a, b = l.split(",")
                out["csv"][a] = float(b)
        except (AssertionError, ValueError) as ex:
            out["hatalar"].append(f"satir {no + 1}: {ex}: {l[:60]}")
    for (e, pol), r in out["kosu"].items():
        v = []
        c = 0
        while (e, pol, c) in parca:
            v += parca[(e, pol, c)]
            c += 1
        if len(v) != 2 * nk:
            out["hatalar"].append(f"senaryo {e} pol {pol}: {len(v) // 2}/{nk} kare")
            r["kod"] = None
        else:
            r["kod"] = np.array(v, dtype=np.uint16).reshape(nk, 2)
    for e in range(out["ns"]):
        for pol in (0, 1):
            if (e, pol) not in out["kosu"]:
                out["hatalar"].append(f"senaryo {e} pol {pol}: E satiri yok")
    return out
