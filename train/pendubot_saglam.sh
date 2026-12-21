#!/usr/bin/env bash
# Pendubot (6 Nm) dayaniklilik testi: RealAIGym yarismasinin robustness_v2 olcutleri (model hatasi, hiz olcum gurultusu,
# tork gurultusu, tork tepkisi, gecikme, darbe; ayni izgara, basari ve puan). Yalnizca ISLEMCI (GPU kullanmaz).
#   bash train/pendubot_saglam.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_saglam.out
# Aglar: usta, 8 bit --olcek max ogrenciler (lin, 16, 32, 64, 16x16, 32x32, 64x64), float 16 / 64 / 32x32; 5 tohum.
# Kontrol hizi 100 Hz (egitim ve kart hizi) ve 500 Hz (paket gibi her benzetim adiminda). Benzetim paketle birebir
# (bulutta dogrulandi, docs/pendubot_sonuc.md). On tahmin: docs/pendubot_saglam_tahmin.md (kosudan once).
# Sonra ozet results/pendubot_saglam_ozet.txt, commit, push. Kesilirse ayni komut (bastan yapar, birkac dakika).
set -e
cd "$(dirname "$0")/.."
if [ -z "$PS_ARKA" ]; then
    git pull -q --rebase --autostash
    python -c "import gymnasium, stable_baselines3, sys; sys.path.insert(0, 'train'); import pendubot" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl' ve 'git pull --rebase --autostash'"; exit 1; }
    [ -f train/pendubot_saglam.py ] || { echo "HATA: train/pendubot_saglam.py yok (git pull calismadi mi?)"; exit 1; }
    for f in data/experts/ppo_pendubot_t6_s0.zip data/experts/pendubot_t6_s0_vecnormalize.pkl results/expert_pendubot_t6_s0.json \
             data/klasik/pendubot_t6_K-64_b8_m_s4.json; do
        [ -f "$f" ] || { echo "HATA: $f yok"; exit 1; }
    done
    PS_ARKA=1 nohup bash "$0" > results/pendubot_saglam.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_saglam.out"; exit 0
fi
set -o pipefail
LOG=results/pendubot_saglam.log
PAR=${PAR:-$(( $(nproc) / 2 ))}; [ "$PAR" -gt 12 ] && PAR=12; [ "$PAR" -lt 1 ] && PAR=1
echo "PENDUBOT SAGLAM basladi $(date '+%F %T'); ayni anda $PAR is, yalnizca islemci" | tee -a "$LOG"
CUDA_VISIBLE_DEVICES="" OMP_NUM_THREADS=1 MKL_NUM_THREADS=1 python train/pendubot_saglam.py --hz 100 500 --is "$PAR" 2>&1 | tee -a "$LOG"
git add -A results/pendubot_saglam* 2>/dev/null || true
git commit -q -m "Pendubot 6 Nm dayaniklilik testi (yarisma robustness_v2 olcutleri, 100 ve 500 Hz); results/pendubot_saglam_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "PENDUBOT SAGLAM BITTI $(date '+%F %T')" | tee -a "$LOG"
