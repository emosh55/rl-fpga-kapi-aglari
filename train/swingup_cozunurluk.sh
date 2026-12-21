#!/usr/bin/env bash
# Swing-up cozunurluk deneyi (esik deneyinin devami, docs/swingup_sonuc.md): esit aralikli K=16 her agi iyilestirdi
# (MLP 0.37 -> 0.68, kapi 2x1024 0.44 -> 0.60) ama hicbiri gecmedi. Soru: kac seviye ve hangi boyut? Terminal kapansa da surer:
#   bash train/swingup_cozunurluk.sh      -> arka planda baslar;  izlemek: tail -f results/swingup_cozunurluk.out
# Tohum 0-2, tani (tau yeniden secilmedi):
#   A. float MLP 16 gizli, esit aralikli K = 32, 64, 128, 256
#   B. float MLP 16 gizli, K=128: yalnizca bir boyut ince (b0-b4) ve bir boyut disinda hepsi ince (h0-h4)
#      boyutlar: 0 x, 1 x_hiz, 2 cos, 3 sin, 4 aci_hizi
#   C. kapi aglari esit aralikli: 2x256 tau 8 (K 32, 64), 2x1024 tau 16 (K 32, 64, 128)
# Kosu basina ~15-20 s (4090), toplam ~20-30 dk. Sonda ozet (results/swingup_cozunurluk_ozet.txt), commit, push.
set -e
cd "$(dirname "$0")/.."
if [ -z "$COZ_ARKA" ]; then
    python -c "import difflogic, gymnasium, sys; sys.path.insert(0, 'train'); import swingup" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    [ -f data/states/swingup_expert_s0.npz ] && [ -f results/expert_swingup_s0.json ] || {
        echo "HATA: swing-up ustasi yok (once train/swingup_tarama.sh)"; exit 1; }
    if pgrep -f "train/pilot.py|train/klasik.py|train/termo_mlp.py" > /dev/null; then
        echo "HATA: hala calisan bir egitim var:"; pgrep -af "train/pilot.py|train/klasik.py|train/termo_mlp.py"; exit 1
    fi
    git pull -q --rebase --autostash
    python train/esik_duzgun.py swingup 16 32 64 128 256 > /dev/null || exit 1
    python train/esik_boyut.py swingup 128 || exit 1
    COZ_ARKA=1 nohup bash "$0" > results/swingup_cozunurluk.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/swingup_cozunurluk.out"; exit 0
fi
set -o pipefail
LOG=results/swingup_cozunurluk.log
TMP=$(mktemp)
G=CartPoleSwingUp-v0
echo "SWING-UP COZUNURLUK basladi $(date '+%F %T')" | tee -a "$LOG"
r() {  # r <betik> <argumanlar...>
    echo "=== $* ===" | tee -a "$LOG"
    if ! python "train/$1" $G "${@:2}" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
for s in 0 1 2; do
    for k in 32 64 128 256; do
        [ -f "results/termo_mlp_swingup_H-16_k${k}u_s$s.json" ] || r termo_mlp.py --hidden 16 --k $k --esik u --seed $s
    done
    for d in 0 1 2 3 4; do for t in b h; do
        [ -f "results/termo_mlp_swingup_H-16_k128$t${d}_s$s.json" ] || r termo_mlp.py --hidden 16 --k 128 --esik $t$d --seed $s
    done; done
    for k in 32 64; do
        [ -f "results/pilot_swingup_G-2x256_k${k}u_tau8_s$s.json" ] || r pilot.py --k $k --esik u --layers 2 --width 256 --tau 8 --seed $s
    done
    for k in 32 64 128; do
        [ -f "results/pilot_swingup_G-2x1024_k${k}u_tau16_s$s.json" ] || r pilot.py --k $k --esik u --layers 2 --width 1024 --tau 16 --seed $s
    done
done
python - <<'PY' | tee -a "$LOG" | tee results/swingup_cozunurluk_ozet.txt
import glob, json, re, numpy as np
def tablo(baslik, desenler):
    print(f"\n{baslik}")
    print("ag                              tohum  secim ort  test ort   min    0.90'i gecen")
    g = {}
    for desen in desenler:
        for f in sorted(glob.glob(desen)):
            d = json.load(open(f)); key = re.sub(r"_s\d+(?=$|_)", "", d["net_id"])
            sel = max(t.get("secim_norm", t.get("secim_ayrik_norm", -9)) for t in d["turlar"])
            g.setdefault(key, []).append((sel, d["test_norm"]))
    for k, v in g.items():
        te = [x[1] for x in v]
        print(f"{k:<32}{len(v)}      {np.mean([x[0] for x in v]):.4f}     {np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
u = json.load(open("results/expert_swingup_s0.json"))
print(f"Swing-up cozunurluk deneyi (tohum 0-2), usta R {u['R_usta']:.1f}. Boyutlar: 0 x, 1 x_hiz, 2 cos, 3 sin, 4 aci_hizi")
tablo("A. float MLP 16 gizli, esit aralikli K:", [f"results/termo_mlp_swingup_H-16_k{k}u_s[012].json" for k in (16, 32, 64, 128, 256)])
tablo("B1. K=128, yalnizca boyut d ince (b<d>), digerleri K=16:", [f"results/termo_mlp_swingup_H-16_k128b{d}_s[012].json" for d in range(5)])
tablo("B2. K=128, boyut d disinda hepsi ince (h<d>):", [f"results/termo_mlp_swingup_H-16_k128h{d}_s[012].json" for d in range(5)])
tablo("C. kapi aglari, esit aralikli:", [f"results/pilot_swingup_G-2x{w}_k{k}u_tau{t}_s[012].json" for w, t in ((256, 8), (1024, 16)) for k in (16, 32, 64, 128)])
print("\nKarsilastirma: 8 bit girisli MLP 16 b8 5/5 0.9998 (swingup_tarama_ozet.txt).")
PY
git add -A data results train
git commit -q -m "Swing-up cozunurluk deneyi: esit aralikli K 32-256, boyut basina K=128, kapi aglari K 32-128 (tohum 0-2); results/swingup_cozunurluk_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "SWING-UP COZUNURLUK BITTI $(date '+%F %T')" | tee -a "$LOG"
