#!/usr/bin/env bash
# Pendubot (6 Nm) GURBUZ EGITIM: rastgele bozulmali ortamda (PendubotT6R-v0, train/pendubot_dr.py: model hatasi, hiz olcum
# gurultusu, tork gurultusu, tork tepkisi, gecikme, darbe; yarisma araliklari) usta ve 8 bit ogrenciler, sonra yarisma
# dayaniklilik testi (train/pendubot_saglam.py) ve nominal egitimle karsilastirma. Yalnizca ISLEMCI (GPU kullanmaz).
#   bash train/pendubot_gurbuz.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_gurbuz.out
# A. usta: 6 Nm nominal ustadan devam, bozulmali ortamda GB_ADIM adim (varsayilan 20M)
# B. 50k durum (bozulmali ortam, gurbuz usta)
# C. ogrenciler (5 tohum, paralel): 64, 32x32, 64x64 8 bit --olcek max; float 64
# D. dayaniklilik testi 100 ve 500 Hz (results/pendubot_saglam_t6r*)
# E. ozet results/pendubot_gurbuz_ozet.txt (iki ortamda test puani + dayaniklilik, nominal egitimle yan yana), commit, push.
# On tahmin: docs/pendubot_gurbuz_tahmin.md (kosudan once). Kesilirse ayni komut: biten adimlar atlanir.
# Bulut denemesi icin: GB_DENEME=1 (git yok), GB_ADIM, GB_KARGS (klasik.py'ye ek), GB_TOHUM, GB_NSTATE.
set -e
cd "$(dirname "$0")/.."
if [ -z "$GB_DENEME" ] && [ -z "$GB_ARKA" ]; then
    git pull -q --rebase --autostash
fi
python -c "import gymnasium, stable_baselines3, sys; sys.path.insert(0, 'train'); import pendubot, pendubot_dr; gymnasium.make('PendubotT6R-v0')" 2>/dev/null || {
    echo "HATA: once 'conda activate fpga-rl' ve 'git pull --rebase --autostash'"; exit 1; }
for f in data/experts/ppo_pendubot_t6_s0.zip data/experts/pendubot_t6_s0_vecnormalize.pkl results/expert_pendubot_t6_s0.json \
         train/pendubot_saglam.py train/pendubot_gurbuz_ozet.py; do
    [ -f "$f" ] || { echo "HATA: $f yok"; exit 1; }
done
if [ -z "$GB_ARKA" ] && [ -z "$GB_DENEME" ]; then
    GB_ARKA=1 nohup bash "$0" > results/pendubot_gurbuz.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_gurbuz.out"; exit 0
fi
set -o pipefail
export CUDA_VISIBLE_DEVICES="" OMP_NUM_THREADS=1 MKL_NUM_THREADS=1
LOG=results/pendubot_gurbuz.log
G=PendubotT6R-v0
ADIM=${GB_ADIM:-20000000}
TOHUMLAR=${GB_TOHUM:-"0 1 2 3 4"}
PAR=${PAR:-$(( $(nproc) / 2 ))}; [ "$PAR" -gt 12 ] && PAR=12; [ "$PAR" -lt 1 ] && PAR=1
echo "PENDUBOT GURBUZ basladi $(date '+%F %T'); usta $ADIM adim; ayni anda $PAR is; yalnizca islemci" | tee -a "$LOG"

if [ ! -f results/expert_pendubot_t6r_s0.json ]; then
    echo "=== A. gurbuz usta ($ADIM adim, nominal ustadan devam) ===" | tee -a "$LOG"
    python train/train_experts.py $G --seed 0 --adim "$ADIM" < /dev/null 2>&1 | grep --line-buffered -v "UserWarning\|logger.warn" | tee -a "$LOG"
fi
if [ ! -f data/states/pendubot_t6r_expert_s0.npz ]; then
    echo "=== B. durum toplama ===" | tee -a "$LOG"
    python train/collect_thresholds.py $G --k 16 --n_states "${GB_NSTATE:-50000}" < /dev/null 2>&1 | tail -3 | tee -a "$LOG"
fi

KILIT=$(mktemp)
kjob() {  # kjob <gizli> <bit> <olcek> <tohum>
    local h=$1 b=$2 o=$3 s=$4 id t ok=0
    id="K-${h//,/x}_b$b"; [ "$o" = max ] && id="${id}_m"
    [ -f "results/klasik_pendubot_t6r_${id}_s$s.json" ] && return 0
    t=$(mktemp)
    python train/klasik.py PendubotT6R-v0 --hidden "$h" --bits "$b" --olcek "$o" --seed "$s" --device cpu $GB_KARGS \
        < /dev/null > "$t" 2>&1 || ok=1
    { flock 9; { echo "=== klasik gurbuz '$h' bit $b olcek $o tohum $s ==="; cat "$t"; } >> "$LOG"; } 9> "$KILIT"
    if [ $ok = 0 ]; then
        echo "$id s$s: $(grep -oE '"test_norm": [-0-9.]+' "$t"), $(grep -oE '"sure_dk": [0-9.]+' "$t")"
    else
        echo "HATA: $id s$s egitimi durdu"; tail -20 "$t"
    fi
    rm -f "$t"; return $ok
}
export -f kjob; export LOG KILIT GB_KARGS
echo "=== C. ogrenciler ===" | tee -a "$LOG"
for s in $TOHUMLAR; do
    for c in "64 8 max" "32,32 8 max" "64,64 8 max" "64 0 std"; do echo "$c $s"; done
done | xargs -P "$PAR" -L 1 bash -c 'kjob "$@"' _ || { echo "HATA: bir ogrenci egitimi durdu (yukarida)"; exit 1; }

echo "=== D. dayaniklilik testi ===" | tee -a "$LOG"
python train/pendubot_saglam.py --on pendubot_t6r --aglar usta K-64_b8_m K-32x32_b8_m K-64x64_b8_m K-64_b0 \
    --tohum $TOHUMLAR --hz 100 500 --is "$PAR" 2>&1 | tee -a "$LOG" | grep --line-buffered -E "genel|Hz|HATA|Error"

echo "=== E. ozet ===" | tee -a "$LOG"
python train/pendubot_gurbuz_ozet.py --is "$PAR" --tohum $TOHUMLAR 2>&1 | tee -a "$LOG"
if [ -z "$GB_DENEME" ]; then
    git add -A results/pendubot_gurbuz* results/pendubot_saglam_t6r* results/klasik_pendubot_t6r_* results/expert_pendubot_t6r_s0.json \
        results/log.md data/klasik/pendubot_t6r_* 2>/dev/null || true
    git commit -q -m "Pendubot gurbuz egitim (bozulmali ortam): usta + 8 bit ogrenciler, yarisma dayaniklilik testi; results/pendubot_gurbuz_ozet.txt" || true
    # git'in kendi ciktisi (ornegin "Created autostash") .out'a yazilirsa, autostash'ten sonra degisen izlenen dosya
    # rebase'i durdurur (2026-11-27'de oldu). Bu yuzden cikti ayri dosyaya.
    GC=$(mktemp)
    git pull --rebase --autostash -q > "$GC" 2>&1 || { cat "$GC"; echo "HATA: git pull; ciktiyi inceleyin"; exit 1; }
    git push -q > "$GC" 2>&1 || { cat "$GC"; echo "HATA: git push; ciktiyi inceleyin"; exit 1; }
    git log --oneline -1
fi
echo "PENDUBOT GURBUZ BITTI $(date '+%F %T')" | tee -a "$LOG"
