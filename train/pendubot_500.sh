#!/usr/bin/env bash
# Pendubot (6 Nm) GURBUZ EGITIM 500 Hz (C secenegi): ayni bozulmali ortam (train/pendubot_dr.py), ama karar her 2 ms'de
# (PendubotT6R5-v0). 500 Hz tanisi (docs/pendubot_sonuc.md) gurbuz politikalarin egitimdeki gecikme dagilimina gore
# eylemi one aldigini, 500 Hz'de bu yuzden coktugunu gosterdi. Soru: 500 Hz'de egitilince hizli karar fayda saglar mi?
# Yalnizca ISLEMCI (GPU kullanmaz).
#   bash train/pendubot_500.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_500.out
# A. usta: 100 Hz gurbuz ustadan devam, 500 Hz'de P5_ADIM adim (varsayilan 40M). 2. deneme (1. deneme coktu, sonuclari
#    results/pendubot_500_ilk/): gamma, GAE lambda, n_steps, batch_size saniye cinsinden 100 Hz egitimle ayni; once 2M adim
#    yalnizca deger agi, sonra clip 0.1, target_kl 0.02; ogrenme hizi 1e-4 ve 3e-4 PARALEL; 5M adimda ort_odul < 600 olan
#    varyant durur. Her 2.5M adimda 20 dogrulama bolumu (tohum 30000-); en iyi agirliklar usta, varyantlardan dogrulamasi
#    iyi olan secilir (train/pendubot_500_sec.py). Hepsi durursa ogrenci egitilmez (on tahmin docs/pendubot_500b_tahmin.md).
# B. 250k durum (500 Hz'de ardisik durumlar daha benzer, bu yuzden 100 Hz'deki 50k'nin 5 kati)
# C. ogrenciler (5 tohum, paralel): 64, 64x32, 64x64 8 bit --olcek max; float 64
# D. dayaniklilik testi 500 ve 100 Hz (results/pendubot_saglam_t6r5)
# E. ozet results/pendubot_500_ozet.txt (100 Hz'de egitilenlerle yan yana), commit, push.
# On tahmin: docs/pendubot_500_tahmin.md (1. deneme), docs/pendubot_500b_tahmin.md (2. deneme). Kesilirse ayni komut:
# biten adimlar atlanir (yarida kalan usta varyanti bastan baslar).
# Bulut denemesi icin: P5_DENEME=1 (git yok, arka plan yok), P5_ADIM, P5_LR, P5_KARGS (klasik.py'ye ek), P5_TOHUM,
# P5_NSTATE, P5_AGLAR; train_experts.py icin PB5_ISINMA, PB5_ESIK_ADIM, PB5_ESIK, PB5_DOG_HER.
set -e
cd "$(dirname "$0")/.."
if [ -z "$P5_DENEME" ] && [ -z "$P5_ARKA" ]; then
    git pull -q --rebase --autostash
fi
python -c "import gymnasium, stable_baselines3, sys; sys.path.insert(0, 'train'); import pendubot, pendubot_dr; gymnasium.make('PendubotT6R5-v0')" 2>/dev/null || {
    echo "HATA: once 'conda activate fpga-rl' ve 'git pull --rebase --autostash'"; exit 1; }
for f in data/pendubot_param.json data/experts/ppo_pendubot_t6r_s0.zip data/experts/pendubot_t6r_s0_vecnormalize.pkl \
         train/pendubot_saglam.py train/pendubot_500_ozet.py train/pendubot_500_sec.py; do
    [ -f "$f" ] || { echo "HATA: $f yok"; exit 1; }
done
if [ -z "$P5_ARKA" ] && [ -z "$P5_DENEME" ]; then
    P5_ARKA=1 nohup bash "$0" > results/pendubot_500.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_500.out"; exit 0
fi
set -o pipefail
export CUDA_VISIBLE_DEVICES="" OMP_NUM_THREADS=1 MKL_NUM_THREADS=1
LOG=results/pendubot_500.log
G=PendubotT6R5-v0
ADIM=${P5_ADIM:-40000000}
LRLER=${P5_LR:-"1e-4 3e-4"}
TOHUMLAR=${P5_TOHUM:-"0 1 2 3 4"}
AGLAR=${P5_AGLAR:-"64:8:max 64,32:8:max 64,64:8:max 64:0:std"}
# nproc OMP_NUM_THREADS=1 gorunce 1 der (1. denemede ogrenciler bu yuzden tek tek egitildi); o degisken olmadan sayilir
PAR=${PAR:-$(( $(env -u OMP_NUM_THREADS -u OMP_THREAD_LIMIT nproc) / 2 ))}; [ "$PAR" -gt 12 ] && PAR=12; [ "$PAR" -lt 1 ] && PAR=1
echo "PENDUBOT 500 Hz (2. deneme) basladi $(date '+%F %T'); usta $ADIM adim, ogrenme hizi $LRLER paralel; ayni anda $PAR is; yalnizca islemci" | tee -a "$LOG"
# 1. denemenin git disindaki dosyalari (usta, durumlar) _ilk adiyla saklanir; git'tekiler results/pendubot_500_ilk/'de.
if [ ! -f results/expert_pendubot_t6r5_s0.json ]; then
    for f in data/experts/ppo_pendubot_t6r5_s0.zip data/experts/pendubot_t6r5_s0_vecnormalize.pkl \
             data/states/pendubot_t6r5_expert_s0.npz data/thresholds_pendubot_t6r5_k16.json; do
        if [ -f "$f" ] && [ ! -f "${f%.*}_ilk.${f##*.}" ]; then
            mv "$f" "${f%.*}_ilk.${f##*.}"; echo "1. deneme saklandi: ${f%.*}_ilk.${f##*.}"
        fi
    done
fi

if [ ! -f results/expert_pendubot_t6r5_s0.json ]; then
    echo "=== A. 500 Hz gurbuz usta ($ADIM adim, 100 Hz gurbuz ustadan devam; ogrenme hizi $LRLER paralel, satir basinda [lr ...]) ===" | tee -a "$LOG"
    PIDS=""
    for lr in $LRLER; do
        [ -f "results/expert_pendubot_t6r5_lr${lr}_s0.json" ] && { echo "lr $lr zaten bitmis, atlandi"; continue; }
        ( PB5_LR=$lr PB5_EK=_lr$lr python train/train_experts.py $G --seed 0 --adim "$ADIM" < /dev/null 2>&1 \
            | grep --line-buffered -v "UserWarning\|logger.warn" | sed -u "s/^/[lr $lr] /" | tee -a "$LOG" ) &
        PIDS="$PIDS $!"
    done
    HATA=0
    for p in $PIDS; do wait "$p" || HATA=1; done
    [ $HATA = 0 ] || { echo "HATA: bir usta egitimi hata verdi (yukarida); ciktiyi inceleyin" | tee -a "$LOG"; exit 1; }
    python train/pendubot_500_sec.py $LRLER | tee -a "$LOG"
fi
# yalnizca ust duzey "durdu" (secim json'unda varyantlarin kendi "durdu" alanlari da var)
if python -c "import json, sys; sys.exit(0 if json.load(open('results/expert_pendubot_t6r5_s0.json')).get('durdu') else 1)"; then
    echo "DURMA KURALI: butun varyantlarda usta 5M adimda esigin altinda kaldi; ogrenci egitilmedi. Sonuc negatif." | tee -a "$LOG"
    if [ -z "$P5_DENEME" ]; then
        git add -A results/pendubot_500* results/expert_pendubot_t6r5*_s0.json results/log.md 2>/dev/null || true
        git commit -q -m "Pendubot 500 Hz gurbuz usta, 2. deneme: durma kurali (butun varyantlar 5M adimda esigin altinda)" || true
        GC=$(mktemp)
        git pull --rebase --autostash -q > "$GC" 2>&1 || { cat "$GC"; echo "HATA: git pull; ciktiyi inceleyin"; exit 1; }
        git push -q > "$GC" 2>&1 || { cat "$GC"; echo "HATA: git push; ciktiyi inceleyin"; exit 1; }
        git log --oneline -1
    fi
    echo "PENDUBOT 500 Hz BITTI (durdu) $(date '+%F %T')" | tee -a "$LOG"
    exit 0
fi
if [ ! -f data/states/pendubot_t6r5_expert_s0.npz ]; then
    echo "=== B. durum toplama ===" | tee -a "$LOG"
    python train/collect_thresholds.py $G --k 16 --n_states "${P5_NSTATE:-250000}" < /dev/null 2>&1 | tail -3 | tee -a "$LOG"
fi

KILIT=$(mktemp)
kjob() {  # kjob <gizli> <bit> <olcek> <tohum>
    local h=$1 b=$2 o=$3 s=$4 id t ok=0
    id="K-${h//,/x}_b$b"; [ "$o" = max ] && id="${id}_m"
    [ -f "results/klasik_pendubot_t6r5_${id}_s$s.json" ] && return 0
    t=$(mktemp)
    python train/klasik.py PendubotT6R5-v0 --hidden "$h" --bits "$b" --olcek "$o" --seed "$s" --device cpu $P5_KARGS \
        < /dev/null > "$t" 2>&1 || ok=1
    { flock 9; { echo "=== klasik 500 Hz gurbuz '$h' bit $b olcek $o tohum $s ==="; cat "$t"; } >> "$LOG"; } 9> "$KILIT"
    if [ $ok = 0 ]; then
        echo "$id s$s: $(grep -oE '"test_norm": [-0-9.]+' "$t"), $(grep -oE '"sure_dk": [0-9.]+' "$t")"
    else
        echo "HATA: $id s$s egitimi durdu"; tail -20 "$t"
        rm -f "results/klasik_pendubot_t6r5_${id}_s$s.json"   # yeniden baslatmada bitmis sayilmasin
    fi
    rm -f "$t"; return $ok
}
export -f kjob; export LOG KILIT P5_KARGS
echo "=== C. ogrenciler ===" | tee -a "$LOG"
for s in $TOHUMLAR; do
    for c in $AGLAR; do echo "${c//:/ } $s"; done
done | xargs -P "$PAR" -L 1 bash -c 'kjob "$@"' _ || { echo "HATA: bir ogrenci egitimi durdu (yukarida)"; exit 1; }

echo "=== D. dayaniklilik testi ===" | tee -a "$LOG"
ADLAR="usta"
for c in $AGLAR; do
    IFS=: read -r h b o <<< "$c"; id="K-${h//,/x}_b$b"; [ "$o" = max ] && id="${id}_m"; ADLAR="$ADLAR $id"
done
python train/pendubot_saglam.py --on pendubot_t6r5 --aglar $ADLAR --tohum $TOHUMLAR --hz 500 100 --is "$PAR" 2>&1 \
    | tee -a "$LOG" | grep --line-buffered -E "genel|Hz|HATA|Error"

echo "=== E. ozet ===" | tee -a "$LOG"
python train/pendubot_500_ozet.py 2>&1 | tee -a "$LOG"
if [ -z "$P5_DENEME" ]; then
    git add -A results/pendubot_500* results/pendubot_saglam_t6r5* results/klasik_pendubot_t6r5_* \
        results/expert_pendubot_t6r5*_s0.json results/log.md data/klasik/pendubot_t6r5_* 2>/dev/null || true
    git commit -q -m "Pendubot gurbuz egitim 500 Hz, 2. deneme (saniye cinsinden ayni PPO ayarlari, deger agi isinmasi, clip 0.1, iki ogrenme hizi, dogrulamayla secim): usta + 8 bit ogrenciler, dayaniklilik testi; results/pendubot_500_ozet.txt" || true
    GC=$(mktemp)
    git pull --rebase --autostash -q > "$GC" 2>&1 || { cat "$GC"; echo "HATA: git pull; ciktiyi inceleyin"; exit 1; }
    git push -q > "$GC" 2>&1 || { cat "$GC"; echo "HATA: git push; ciktiyi inceleyin"; exit 1; }
    git log --oneline -1
fi
echo "PENDUBOT 500 Hz BITTI $(date '+%F %T')" | tee -a "$LOG"
