#!/usr/bin/env bash
# LunarLander kapi aglari: boyut ve tau taramasi (tau secim kumesine gore, test kullanilmaz), secilen tau 5 tohum.
# Once train/lunar_kur.sh bitmis olmali (usta + esikler). GPU makinesinde:  bash train/lunar_tarama.sh   (1-2 saat)
set -e
LOG=results/lunar_tarama.log
python -c "import difflogic, gymnasium; gymnasium.make('LunarLander-v3')" 2>/dev/null || {
    echo "HATA: once 'conda activate fpga-rl' (difflogic ve Box2D bu ortamda)"; exit 1; }
[ -f results/expert_lunarlander_s0.json ] || { echo "HATA: usta yok, once train/lunar_kur.sh"; exit 1; }
python -c "import json, sys; r = json.load(open('results/expert_lunarlander_s0.json')); print('R_usta', r['R_usta'], 'R_rastgele', r['R_rastgele']); sys.exit(r['R_usta'] < 200)" || {
    echo "HATA: usta 200'un altinda, tarama baslatilmadi. Ciktiyi inceleyin."; exit 1; }
TMP=$(mktemp)
run() {
    echo "=== $* ===" | tee -a "$LOG"
    if ! python train/pilot.py "$@" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|secilen_tur|sure_dk)"' "$TMP"
}
have() { [ -f "results/pilot_lunarlander_G-2x$1_k16_tau$2_s$3.json" ]; }
for w in 64 128 256 512 1024; do          # kucukten buyuge: ilk sonuclar erken gelir
    for t in 2 4 8; do for s in 0 1 2; do have $w $t $s || run LunarLander-v3 --width $w --tau $t --seed $s; done; done
done
echo "1. ASAMA BITTI" | tee -a "$LOG"
python train/tau_sec.py --liste | grep LunarLander > results/tau_secimi_lunar.txt
cat results/tau_secimi_lunar.txt | tee -a "$LOG"
while read task name w t; do
    for s in 3 4; do have $w $t $s || run $task --width $w --tau $t --seed $s; done
done < results/tau_secimi_lunar.txt
python train/tau_sec.py | grep -E "gorev|LunarLander" | tee -a "$LOG"
python gen/check_ref_play.py data/nets/lunarlander_*.json 2>&1 | tee -a "$LOG" | grep -E "FARKLI|SONUC"
python gen/check_c.py data/nets/lunarlander_*.json 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC"
git add -A data results contract gen/out
git commit -q -m "LunarLander: boyut ve tau taramasi, secilen tau 5 tohum"
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "LUNAR TARAMASI BITTI" | tee -a "$LOG"
