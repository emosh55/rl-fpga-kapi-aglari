#!/usr/bin/env bash
# LunarLander: yeten en kucuk ag (kapi sayisina gore) derin/ara genislikte de 2x256 mi? Terminal kapansa da surer:
#   bash train/lunar_derin.sh       -> arka planda baslar;  izlemek: tail -f results/lunar_derin.out
# Izgara (tohum 0-2): 3x128 tau 2/3/6 (4 ve 8 lunar_ek'te), 3x192 ve 3x256 tau 4/8, 2x192 tau 4/8.
# Her (katman, genislik) icin tau YALNIZCA secim kumesine gore (tohum 0-2 ortalamasi) secilir, secilene tohum 3-4.
# Sonra tablo (kullanilan kapi dahil), dogrulama, commit, push.
set -e
cd "$(dirname "$0")/.."
if [ -z "$LUNAR_DERIN_ARKA" ]; then
    python -c "import difflogic, gymnasium; gymnasium.make('LunarLander-v3')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    if pgrep -f "lunar_tarama.sh|train/pilot.py" > /dev/null || { [ -f results/lunar_derin.pid ] && kill -0 "$(cat results/lunar_derin.pid)" 2>/dev/null; }; then
        echo "HATA: hala calisan bir egitim var, bitmesini bekleyin:"; pgrep -af "lunar_tarama.sh|train/pilot.py"; exit 1
    fi
    LUNAR_DERIN_ARKA=1 nohup bash "$0" > results/lunar_derin.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/lunar_derin.out"; exit 0
fi
set -o pipefail
echo $$ > results/lunar_derin.pid; trap 'rm -f results/lunar_derin.pid' EXIT
LOG=results/lunar_derin.log
TMP=$(mktemp)
run() {
    echo "=== $* ===" | tee -a "$LOG"
    if ! python train/pilot.py LunarLander-v3 "$@" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
have() { [ -f "results/pilot_lunarlander_G-$1x$2_k16_tau$3_s$4.json" ]; }
IZGARA="3 128 2|3 128 3|3 128 6|3 192 4|3 192 8|3 256 4|3 256 8|2 192 4|2 192 8"
IFS='|' read -ra CFG <<< "$IZGARA"
for c in "${CFG[@]}"; do read -r L w t <<< "$c"
    for s in 0 1 2; do have $L $w $t $s || run --layers $L --width $w --tau $t --seed $s; done
done
# tau secimi: (katman, genislik) basina, secim kumesi skorunun tohum 0-2 ortalamasi (test kullanilmaz)
python - > results/tau_secimi_lunar_derin.txt <<'PY'
import glob, json, re, collections, numpy as np
r = collections.defaultdict(dict)
for f in glob.glob("results/pilot_lunarlander_G-*_k16_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-(\d+)x(\d+)_k16_tau([\d.]+)_s(\d+)", d["net_id"])
    if m and int(m[4]) < 3:
        r[(int(m[1]), int(m[2]))].setdefault(float(m[3]), []).append(max(t["secim_ayrik_norm"] for t in d["turlar"]))
for (L, w) in [(3, 128), (3, 192), (3, 256), (2, 192)]:
    aday = [(np.mean(v), t) for t, v in r[(L, w)].items() if len(v) == 3]
    print(L, w, f"{max(aday)[1]:g}")
PY
echo "Secilen tau (secim kumesi):" | tee -a "$LOG"; cat results/tau_secimi_lunar_derin.txt | tee -a "$LOG"
while read -r L w t; do
    for s in 3 4; do have $L $w $t $s || run --layers $L --width $w --tau $t --seed $s; done
done < results/tau_secimi_lunar_derin.txt
python - <<'PY' | tee -a "$LOG"
import glob, json, re, sys, collections, numpy as np
sys.path.insert(0, "gen"); import ref, gen_c
g = collections.defaultdict(list)
for f in glob.glob("results/pilot_lunarlander_G-*_k16_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-(\d+)x(\d+)_k16_tau([\d.]+)_s(\d+)", d["net_id"])
    if not m: continue
    net = ref.load_net(f"data/nets/lunarlander_{d['net_id']}.json")
    kapi = sum(len(x) for x in gen_c.used_sets(net)[1:])
    sel = max(t["secim_ayrik_norm"] for t in d["turlar"])
    g[(int(m[1]), int(m[2]), float(m[3]))].append((int(m[4]), sel, d["test_norm"], kapi))
print("LunarLander  ag      tau  secim(s0-2)  tohum  test ort   min    0.90'i gecen  kapi(ort)")
for (L, w, t), v in sorted(g.items()):
    s02 = [x[1] for x in v if x[0] < 3]; te = [x[2] for x in v]
    print(f"LunarLander  {L}x{w:<5} {t:>4g}  {np.mean(s02):.4f}       {len(v)}    {np.mean(te):.4f}   {min(te):.4f}  "
          f"{sum(x >= .9 for x in te)}/{len(te)}         {np.mean([x[3] for x in v]):.0f}")
PY
python gen/check_ref_play.py data/nets/lunarlander_*.json 2>&1 | tee -a "$LOG" | grep -E "FARKLI|SONUC"
python gen/check_c.py data/nets/lunarlander_*.json 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC"
git add -A data results contract gen/out ":!results/lunar_derin.pid"
git commit -q -m "LunarLander derinlik/genislik: 3x128, 3x192, 3x256, 2x192, secilen tau 5 tohum" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "LUNAR DERIN BITTI" | tee -a "$LOG"
