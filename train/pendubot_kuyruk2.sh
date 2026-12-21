#!/usr/bin/env bash
# Pendubot GPU makinesi sirasi (2026-11-27), yalnizca ISLEMCI:
#   1. 500 Hz cokusunun tanisi: train/pendubot_hiz.py (on tahmin docs/pendubot_hiz_tahmin.md), sonra commit + push
#   2. gurbuzluk icin en kucuk 8 bit ag: 96, 128, 64x32, 48x48 (5 tohum, bozulmali ortam), dayaniklilik testi 100/500 Hz,
#      ozet results/pendubot_boyut_ozet.txt (on tahmin docs/pendubot_boyut_tahmin.md), sonra commit + push
#   bash train/pendubot_kuyruk2.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_kuyruk2.out
# Kesilirse ayni komut: biten adimlar atlanir (tani sonucu ya da ogrenci dosyasi varsa).
set -e
cd "$(dirname "$0")/.."
if [ -z "$KY_ARKA" ]; then
    git pull -q --rebase --autostash
fi
python -c "import gymnasium, stable_baselines3, sys; sys.path.insert(0, 'train'); import pendubot, pendubot_dr" 2>/dev/null || {
    echo "HATA: once 'conda activate fpga-rl' ve 'git pull --rebase --autostash'"; exit 1; }
for f in data/experts/ppo_pendubot_t6_s0.zip data/experts/ppo_pendubot_t6r_s0.zip results/expert_pendubot_t6r_s0.json \
         data/states/pendubot_t6r_expert_s0.npz train/pendubot_hiz.py; do
    [ -f "$f" ] || { echo "HATA: $f yok"; exit 1; }
done
if [ -z "$KY_ARKA" ]; then
    KY_ARKA=1 nohup bash "$0" > results/pendubot_kuyruk2.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_kuyruk2.out"; exit 0
fi
set -o pipefail
export CUDA_VISIBLE_DEVICES="" OMP_NUM_THREADS=1 MKL_NUM_THREADS=1
LOG=results/pendubot_kuyruk2.log
TOHUMLAR="0 1 2 3 4"
PAR=${PAR:-$(( $(nproc) / 2 ))}; [ "$PAR" -gt 12 ] && PAR=12; [ "$PAR" -lt 1 ] && PAR=1
echo "PENDUBOT KUYRUK2 basladi $(date '+%F %T'); ayni anda $PAR is ($(nproc) cekirdek); yalnizca islemci" | tee -a "$LOG"

gonder() {  # gonder <mesaj> <dosyalar...>: git ciktisi .out'a degil (autostash sonrasi degisen .out rebase'i durdurur)
    local m=$1; shift
    git add -A "$@" 2>/dev/null || true
    git commit -q -m "$m" || true
    local GC; GC=$(mktemp)
    git pull --rebase --autostash -q > "$GC" 2>&1 || { cat "$GC"; echo "HATA: git pull; ciktiyi inceleyin"; exit 1; }
    git push -q > "$GC" 2>&1 || { cat "$GC"; echo "HATA: git push; ciktiyi inceleyin"; exit 1; }
    git log --oneline -1
}

echo "=== 1. 500 Hz tanisi ===" | tee -a "$LOG"
if [ ! -f results/pendubot_hiz_ozet.txt ]; then
    python train/pendubot_hiz.py --is "$PAR" 2>&1 | tee -a "$LOG" || {
        echo "HATA: pendubot_hiz.py durdu, bakin: $LOG"; exit 1; }
    gonder "Pendubot 500 Hz tanisi (train/pendubot_hiz.py): hiz taramasi, 500 Hz mudahaleleri, davranis; results/pendubot_hiz_ozet.txt" \
        results/pendubot_hiz.csv results/pendubot_hiz_davranis.csv results/pendubot_hiz_ozet.txt
fi
echo "TANI BITTI $(date '+%F %T')" | tee -a "$LOG"

KILIT=$(mktemp)
kjob() {  # kjob <gizli> <bit> <olcek> <tohum>
    local h=$1 b=$2 o=$3 s=$4 id t ok=0
    id="K-${h//,/x}_b$b"; [ "$o" = max ] && id="${id}_m"
    [ -f "results/klasik_pendubot_t6r_${id}_s$s.json" ] && return 0
    t=$(mktemp)
    python train/klasik.py PendubotT6R-v0 --hidden "$h" --bits "$b" --olcek "$o" --seed "$s" --device cpu \
        < /dev/null > "$t" 2>&1 || ok=1
    { flock 9; { echo "=== klasik gurbuz '$h' bit $b olcek $o tohum $s ==="; cat "$t"; } >> "$LOG"; } 9> "$KILIT"
    if [ $ok = 0 ]; then
        echo "$id s$s: $(grep -oE '"test_norm": [-0-9.]+' "$t"), $(grep -oE '"macs": [0-9]+' "$t"), $(grep -oE '"sure_dk": [0-9.]+' "$t")"
    else
        echo "HATA: $id s$s egitimi durdu"; tail -20 "$t"
    fi
    rm -f "$t"; return $ok
}
export -f kjob; export LOG KILIT
echo "=== 2a. gurbuz ogrenciler: 96, 128, 64x32, 48x48 ===" | tee -a "$LOG"
for s in $TOHUMLAR; do
    for c in "96 8 max" "128 8 max" "64,32 8 max" "48,48 8 max"; do echo "$c $s"; done
done | xargs -P "$PAR" -L 1 bash -c 'kjob "$@"' _ || { echo "HATA: bir ogrenci egitimi durdu (yukarida)"; exit 1; }

YENI="K-96_b8_m K-128_b8_m K-64x32_b8_m K-48x48_b8_m"
HEPSI="usta K-64_b8_m K-32x32_b8_m K-64x64_b8_m K-64_b0 $YENI"
echo "=== 2b. dayaniklilik testi (eski + yeni gurbuz aglar) ===" | tee -a "$LOG"
python train/pendubot_saglam.py --on pendubot_t6r --aglar $HEPSI --tohum $TOHUMLAR --hz 100 500 --is "$PAR" 2>&1 \
    | tee -a "$LOG" | grep --line-buffered -E "Hz  genel|HATA|Error"
echo "=== 2c. ozet ===" | tee -a "$LOG"
python train/pendubot_gurbuz_ozet.py --is "$PAR" --tohum $TOHUMLAR --aglar $HEPSI --cikti results/pendubot_boyut_ozet.txt \
    2>&1 | tee -a "$LOG"
gonder "Pendubot gurbuzluk icin en kucuk 8 bit ag: 96, 128, 64x32, 48x48 (5 tohum); results/pendubot_boyut_ozet.txt" \
    results/pendubot_boyut_ozet.txt results/pendubot_saglam_t6r* results/klasik_pendubot_t6r_* data/klasik/pendubot_t6r_* \
    results/log.md
echo "PENDUBOT KUYRUK2 BITTI $(date '+%F %T')" | tee -a "$LOG"
