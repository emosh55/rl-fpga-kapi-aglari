#!/usr/bin/env bash
# Swing-up tani koşusu: kapi aglari neden kaliyor (2x1024'e kadar en iyisi 0.46)? Terminal kapansa da surer:
#   bash train/swingup_tani.sh       -> arka planda baslar;  izlemek: tail -f results/swingup_tani.out
# Uc soru, her biri tohum 0-2 (tani; "gecti" iddiasi degil, secim ve test ayri raporlanir):
#   A. Giris kodlamasi: termometre bitleri uzerinde float MLP (train/termo_mlp.py). 16 ve 64 gizli birim K=16'da,
#      16 gizli birim K=64'te. 8 bitlik girisli 16 MLP 5/5 geciyordu; bu da kalirsa sorun termometrede.
#   B. Cozunurluk: kapi aglari K=32 (W=5) ve K=64 (W=10), 2x256 tau 8 ve 2x1024 tau 16 (K=16'da secilen tau'lar).
#   C. Egitim butcesi: 2x1024 K=16 tau 16, tur basina 4 kat adim (--steps 20000).
# Yaklasik 1 saat (4090). Sonda ozet (results/swingup_tani_ozet.txt), commit, push.
set -e
cd "$(dirname "$0")/.."
if [ -z "$TANI_ARKA" ]; then
    python -c "import difflogic, gymnasium, sys; sys.path.insert(0, 'train'); import swingup" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    [ -f data/states/swingup_expert_s0.npz ] && [ -f results/expert_swingup_s0.json ] || {
        echo "HATA: swing-up ustasi yok (once train/swingup_tarama.sh)"; exit 1; }
    if pgrep -f "train/pilot.py|train/klasik.py|train/termo_mlp.py" > /dev/null; then
        echo "HATA: hala calisan bir egitim var:"; pgrep -af "train/pilot.py|train/klasik.py|train/termo_mlp.py"; exit 1
    fi
    git pull -q --rebase --autostash
    python train/esik_k.py 32 64 --gorev swingup || exit 1
    TANI_ARKA=1 nohup bash "$0" > results/swingup_tani.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/swingup_tani.out"; exit 0
fi
set -o pipefail
LOG=results/swingup_tani.log
TMP=$(mktemp)
G=CartPoleSwingUp-v0
echo "SWING-UP TANI basladi $(date '+%F %T')" | tee -a "$LOG"
r() {  # r <betik> <argumanlar...>
    echo "=== $* ===" | tee -a "$LOG"
    if ! python "train/$1" $G "${@:2}" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
for s in 0 1 2; do
    for c in "16 16" "64 16" "16 64"; do read -r h k <<< "$c"
        [ -f "results/termo_mlp_swingup_H-${h}_k${k}_s$s.json" ] || r termo_mlp.py --hidden "$h" --k "$k" --seed $s
    done
done
for s in 0 1 2; do
    for k in 32 64; do
        [ -f "results/pilot_swingup_G-2x256_k${k}_tau8_s$s.json" ]  || r pilot.py --k $k --layers 2 --width 256 --tau 8 --seed $s
        [ -f "results/pilot_swingup_G-2x1024_k${k}_tau16_s$s.json" ] || r pilot.py --k $k --layers 2 --width 1024 --tau 16 --seed $s
    done
    [ -f "results/pilot_swingup_G-2x1024_k16_tau16_s${s}_st20000.json" ] || r pilot.py --k 16 --layers 2 --width 1024 --tau 16 --seed $s --steps 20000
done
python - <<'PY' | tee -a "$LOG" | tee results/swingup_tani_ozet.txt
import glob, json, re, numpy as np
def tablo(baslik, desen):
    print(f"\n{baslik}")
    print("ag                              tohum  secim ort  test ort   min    0.90'i gecen")
    g = {}
    for f in sorted(glob.glob(desen)):
        d = json.load(open(f)); key = re.sub(r"_s\d+(?=$|_)", "", d["net_id"])
        sel = max(t.get("secim_norm", t.get("secim_ayrik_norm", -9)) for t in d["turlar"])
        g.setdefault(key, []).append((sel, d["test_norm"]))
    for k, v in sorted(g.items()):
        te = [x[1] for x in v]
        print(f"{k:<32}{len(v)}      {np.mean([x[0] for x in v]):.4f}     {np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
u = json.load(open("results/expert_swingup_s0.json"))
print(f"Swing-up tani (tohum 0-2), usta R {u['R_usta']:.1f}")
tablo("A. Termometre bitleri uzerinde float MLP (giris kodlamasi):", "results/termo_mlp_swingup_*.json")
tablo("B. Kapi aglari, K=32 / 64 (cozunurluk):", "results/pilot_swingup_G-2x*_k[36][24]_tau*_s[012].json")
tablo("C. Kapi agi 2x1024 K=16, 4 kat adim (egitim butcesi):", "results/pilot_swingup_G-2x1024_k16_tau16_s[012]_st20000.json")
print("\nKarsilastirma (swingup_tarama_ozet.txt): 8 bit girisli MLP 16 b8 5/5 0.9998; kapi 2x1024 K=16 tau 16 test ort 0.4593.")
PY
git add -A data results train
git commit -q -m "Swing-up tani: termometre uzerinde float MLP, K=32/64 kapi aglari, 4 kat egitim adimi (tohum 0-2); results/swingup_tani_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "SWING-UP TANI BITTI $(date '+%F %T')" | tee -a "$LOG"
