#!/usr/bin/env bash
# LunarLander ek kontroller (lunar_tarama.sh bittikten sonra). Terminal kapansa da surer:
#   bash train/lunar_ek.sh          -> arka planda baslar;  izlemek: tail -f results/lunar_ek.out
# A) tau izgara kenari: 2x256/512/1024'te en iyi tau 8 = izgaranin ust ucu -> tau 16 (1024'te 32 de), tohum 0-2.
# B) egitim butcesi: kucuk aglarin (2x64, 2x128) kalmasi butce yetersizliginden mi? --steps 20000 (4 kat), tohum 0-2.
# C) derinlik: 3x128 ve 4x128, tau 4 ve 8, tohum 0-2 (ayni kapi sayisinda daha derin ag geciyor mu?).
# Sonra tau secimi yeniden (yalnizca secim kumesi), secilen tau degistiyse tohum 3-4, dogrulama, commit, push.
set -e
cd "$(dirname "$0")/.."
if [ -z "$LUNAR_EK_ARKA" ]; then
    python -c "import difflogic, gymnasium; gymnasium.make('LunarLander-v3')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    if pgrep -f "lunar_tarama.sh|train/pilot.py" > /dev/null || { [ -f results/lunar_ek.pid ] && kill -0 "$(cat results/lunar_ek.pid)" 2>/dev/null; }; then
        echo "HATA: hala calisan bir egitim var, bitmesini bekleyin:"; pgrep -af "lunar_tarama.sh|train/pilot.py"; exit 1
    fi
    [ -f results/pilot_lunarlander_G-2x1024_k16_tau8_s4.json ] || { echo "HATA: once lunar_tarama.sh bitmeli"; exit 1; }
    LUNAR_EK_ARKA=1 nohup bash "$0" > results/lunar_ek.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/lunar_ek.out"; exit 0
fi
set -o pipefail
echo $$ > results/lunar_ek.pid; trap 'rm -f results/lunar_ek.pid' EXIT
LOG=results/lunar_ek.log
TMP=$(mktemp)
run() {
    echo "=== $* ===" | tee -a "$LOG"
    if ! python train/pilot.py LunarLander-v3 "$@" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
have() { [ -f "results/pilot_lunarlander_$1.json" ]; }
echo "A) tau izgara kenari" | tee -a "$LOG"
for wt in "256 16" "512 16" "1024 16" "1024 32"; do set -- $wt
    for s in 0 1 2; do have "G-2x$1_k16_tau$2_s$s" || run --width $1 --tau $2 --seed $s; done; done
echo "B) egitim butcesi (--steps 20000)" | tee -a "$LOG"
for w in 64 128; do for s in 0 1 2; do
    have "G-2x${w}_k16_tau4_s${s}_st20000" || run --width $w --tau 4 --seed $s --steps 20000; done; done
echo "C) derinlik" | tee -a "$LOG"
for L in 3 4; do for t in 4 8; do for s in 0 1 2; do
    have "G-${L}x128_k16_tau${t}_s$s" || run --layers $L --width 128 --tau $t --seed $s; done; done; done
python train/tau_sec.py --liste | grep LunarLander > results/tau_secimi_lunar.txt
echo "Secilen tau (secim kumesi):" | tee -a "$LOG"; cat results/tau_secimi_lunar.txt | tee -a "$LOG"
while read task name w t; do
    for s in 3 4; do have "G-2x${w}_k16_tau${t}_s$s" || run --width $w --tau $t --seed $s; done
done < results/tau_secimi_lunar.txt
python train/tau_sec.py | grep -E "gorev|LunarLander" | tee -a "$LOG"
python - <<'PY' | tee -a "$LOG"
import glob, json, re, collections, numpy as np
g = collections.defaultdict(list)
for f in glob.glob("results/pilot_lunarlander_G-*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-(\d+)x(\d+)_k16_tau([\d.]+)_s(\d+)(_st\d+)?", d["net_id"])
    if m and (m[1] != "2" or m[5]):
        g[(m[1], m[2], m[3], m[5] or "")].append(d["test_norm"])
print("ek ayarlar   katman x genislik  tau  butce   tohum  test ort   min   0.90'i gecen")
for (L, w, t, st), v in sorted(g.items(), key=lambda kv: (int(kv[0][0]), int(kv[0][1]), float(kv[0][2]))):
    print(f"LunarLander  {L}x{w:<5}  {t:>4}  {st or '5000':>8}  {len(v):>3}   {np.mean(v):.4f}  {min(v):.4f}  {sum(x >= .9 for x in v)}/{len(v)}")
PY
python gen/check_ref_play.py data/nets/lunarlander_*.json 2>&1 | tee -a "$LOG" | grep -E "FARKLI|SONUC"
python gen/check_c.py data/nets/lunarlander_*.json 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC"
git add -A data results contract gen/out ":!results/lunar_ek.pid"
git commit -q -m "LunarLander ek: tau 16/32, egitim butcesi, 3-4 katman" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "LUNAR EK BITTI" | tee -a "$LOG"
