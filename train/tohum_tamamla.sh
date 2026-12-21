#!/usr/bin/env bash
# H1 icin tum boyutlari 5 tohuma tamamla + Acrobot 2x128'i kurala gore tau 7 ile egit + CartPole 2x64 tau taramasi
# (analiz dokumani bolum 4). GPU makinesinde, repo kokunden, conda env fpga-rl acikken:  bash train/tohum_tamamla.sh
# Sonunda C ve referans dogrulamasini da kosar. Tahmini sure 20-40 dk.
set -e
LOG=results/tohum5_egitim.log
run() {
    echo "=== $* ===" | tee -a "$LOG"
    python train/pilot.py "$@" 2>&1 | tee -a "$LOG" | grep -E '"(net_id|test_norm|secilen_tur|sure_dk)"'
}
tau_cp() { python -c "import math;print(round(math.sqrt($1/2)))"; }
tau_ac() { python -c "import math;print(round(math.sqrt($1/3)))"; }

# 1) CartPole: 2x128 tohum 2-4 (pilot tarifi tau 8 = kural), diger boyutlar tohum 3-4
for s in 2 3 4; do run CartPole-v1 --width 128 --tau 8 --seed $s; done
for s in 3 4; do for w in 32 64 512 1024; do run CartPole-v1 --width $w --tau $(tau_cp $w) --seed $s; done; done

# 2) Acrobot: 2x128 kurala gore tau 7 (pilot tau 8 ile egitilmisti, o ayrica kalir), tohum 0-4; diger boyutlar tohum 3-4
for s in 0 1 2 3 4; do run Acrobot-v1 --width 128 --tau $(tau_ac 128) --seed $s; done
for s in 3 4; do for w in 64 512 1024; do run Acrobot-v1 --width $w --tau $(tau_ac $w) --seed $s; done; done

# 3) CartPole 2x64 tau taramasi (kural tau 6 zaten var): tau 3 ve 12, tohum 0-2
for t in 3 12; do for s in 0 1 2; do run CartPole-v1 --width 64 --tau $t --seed $s; done; done
echo "EGITIM BITTI" | tee -a "$LOG"

# 4) Dogrulama: referans oyunu pilot test_R'yi tekrar etmeli, uretilen C altin vektorlerle 0 hata vermeli
python gen/check_ref_play.py 2>&1 | tee -a "$LOG" | grep -E "FARKLI|SONUC"
python gen/check_c.py 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC"
echo "TOHUM TAMAMLAMA BITTI" | tee -a "$LOG"
