#!/usr/bin/env bash
# tau taramasi (analiz dokumani 4.3): kucuk aglarda tau'yu SECIM kumesine gore sec, secilen tau'yu 5 tohuma tamamla.
# 1. asama: her boyut ve tau icin tohum 0-2 (varsa atlanir). 2. asama: train/tau_sec.py tau'yu tohum 0-2'nin secim
# puanina gore secer (test kumesi kullanilmaz), secilen tau icin eksik tohum 3-4 egitilir. Sonda dogrulama.
# GPU makinesinde, repo kokunden, conda env fpga-rl acikken:  bash train/tau_tarama.sh
# Yapilmis kosular atlanir; ikinci kez calistirinca yalnizca yeni eklenen boyutlar egitilir.
set -e
LOG=results/tau_tarama.log
run() {
    echo "=== $* ===" | tee -a "$LOG"
    python train/pilot.py "$@" < /dev/null 2>&1 | tee -a "$LOG" | grep -E '"(net_id|test_norm|secilen_tur)"'
}
have() { [ -f "results/pilot_$1_G-2x$2_k16_tau$3_s$4.json" ]; }
grid() {   # grid Gorev-v1 gorev genislik tau...
    local task=$1 name=$2 w=$3; shift 3
    for t in "$@"; do for s in 0 1 2; do have $name $w $t $s || run $task --width $w --tau $t --seed $s; done; done
}

grid CartPole-v1 cartpole 32  1 2 3 4 6
grid CartPole-v1 cartpole 64  1 2 3 4 6
grid CartPole-v1 cartpole 128 2 3 4 6 8
grid Acrobot-v1  acrobot  48  2 3 4 6
grid Acrobot-v1  acrobot  64  2 3 5
grid Acrobot-v1  acrobot  128 2 3 4 5 7
# buyuk aglar (kural tau: CartPole 16/23, Acrobot 13/18); H1 egrisi ve H2 karsilastirmasi adil olsun diye
grid CartPole-v1 cartpole 512  4 8 16
grid CartPole-v1 cartpole 1024 4 8 23
grid Acrobot-v1  acrobot  512  3 6 13
grid Acrobot-v1  acrobot  1024 3 6 18
echo "1. ASAMA BITTI" | tee -a "$LOG"

python train/tau_sec.py --liste > results/tau_secimi.txt
cat results/tau_secimi.txt | tee -a "$LOG"
while read task name w t; do
    for s in 3 4; do have $name $w $t $s || run $task --width $w --tau $t --seed $s; done
done < results/tau_secimi.txt
echo "2. ASAMA BITTI" | tee -a "$LOG"

python train/tau_sec.py | tee -a "$LOG"
python gen/check_ref_play.py 2>&1 | tee -a "$LOG" | grep -E "FARKLI|SONUC"
python gen/check_c.py 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC"
echo "TAU TARAMASI BITTI" | tee -a "$LOG"
