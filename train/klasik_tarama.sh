#!/usr/bin/env bash
# H3 (1. adim): klasik ogrenci aglari (train/klasik.py), uc gorev, 8 bit, 4 bit ve float basvuru, tohum 0-2.
# Her (gorev, bit) icin SECIM kumesine gore 0.90'i gecen en kucuk ag (MAC sayisina gore) tohum 3-4 ile tamamlanir.
# Terminal kapansa da surer (lunar_derin.sh ile ayni anda calisabilir):
#   bash train/klasik_tarama.sh      -> arka planda;  izlemek: tail -f results/klasik_tarama.out
set -e
cd "$(dirname "$0")/.."
if [ -z "$KLASIK_ARKA" ]; then
    python -c "import torch, stable_baselines3, gymnasium; gymnasium.make('LunarLander-v3')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    if [ -f results/klasik_tarama.pid ] && kill -0 "$(cat results/klasik_tarama.pid)" 2>/dev/null; then
        echo "HATA: klasik_tarama zaten calisiyor (PID $(cat results/klasik_tarama.pid))"; exit 1; fi
    KLASIK_ARKA=1 nohup bash "$0" > results/klasik_tarama.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/klasik_tarama.out"; exit 0
fi
set -o pipefail
echo $$ > results/klasik_tarama.pid; trap 'rm -f results/klasik_tarama.pid' EXIT
LOG=results/klasik_tarama.log
TMP=$(mktemp)
run() {
    echo "=== $* ===" | tee -a "$LOG"
    if ! python train/klasik.py "$@" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|macs|test_norm|disa_aktarim_farki_2000|sure_dk)"' "$TMP" || true
}
ad() { local h=$1; [ -z "$h" ] && h=lin; echo "K-${h//,/x}_b$2_s$3"; }
have() { [ -f "results/klasik_$1_$(ad "$2" $3 $4).json" ]; }
declare -A KUME=( [CartPole-v1]="lin 4 8 16 8,8 16,16" [Acrobot-v1]="lin 8 16 32 16,16"
                  [LunarLander-v3]="lin 16 32 64 32,32 64,64" )
declare -A AD=( [CartPole-v1]=cartpole [Acrobot-v1]=acrobot [LunarLander-v3]=lunarlander )
for b in 8 4 0; do
    for task in CartPole-v1 Acrobot-v1 LunarLander-v3; do
        for h in ${KUME[$task]}; do [ "$h" = lin ] && h=""
            for s in 0 1 2; do have ${AD[$task]} "$h" $b $s || run $task --hidden "$h" --bits $b --seed $s; done
        done
    done
done
echo "1. ASAMA BITTI" | tee -a "$LOG"
python - > results/klasik_secim.txt <<'PY'
import glob, json, collections, numpy as np
g = collections.defaultdict(list)
for f in glob.glob("results/klasik_*_K-*.json"):
    d = json.load(open(f))
    if d["args"]["seed"] < 3:
        g[(d["task"], d["bits"], ",".join(map(str, d["hidden"])), d["macs"])].append(d["secim_norm"])
for task in ("CartPole-v1", "Acrobot-v1", "LunarLander-v3"):
    for b in (8, 4, 0):
        aday = sorted((m, h) for (t, bb, h, m), v in g.items() if t == task and bb == b and len(v) == 3 and np.mean(v) >= 0.90)
        if aday:
            print(task, b, aday[0][1] or "-")
PY
echo "Secilen (secim kumesinde 0.90'i gecen en kucuk):" | tee -a "$LOG"; cat results/klasik_secim.txt | tee -a "$LOG"
while read -r task b h; do [ "$h" = "-" ] && h=""
    for s in 3 4; do have ${AD[$task]} "$h" $b $s || run $task --hidden "$h" --bits $b --seed $s; done
done < results/klasik_secim.txt
python - <<'PY' | tee -a "$LOG"
import glob, json, collections, numpy as np
g = collections.defaultdict(list)
for f in glob.glob("results/klasik_*_K-*.json"):
    d = json.load(open(f))
    g[(d["task"], d["bits"], d["macs"], "x".join(map(str, d["hidden"])) or "lin")].append(d)
print("gorev          ag       bit   MAC  secim(s0-2)  tohum  test ort   min    0.90'i gecen")
for (t, b, m, h), v in sorted(g.items(), key=lambda kv: (kv[0][0], -kv[0][1] % 9, kv[0][2])):
    s02 = [d["secim_norm"] for d in v if d["args"]["seed"] < 3]; te = [d["test_norm"] for d in v]
    print(f"{t:<14} {h:<8} {b:>3} {m:>5}  {np.mean(s02):.4f}       {len(v)}    {np.mean(te):.4f}   {min(te):.4f}  "
          f"{sum(x >= .9 for x in te)}/{len(te)}")
PY
git add -A data/klasik results ":!results/klasik_tarama.pid"
git commit -q -m "H3 1. adim: klasik ogrenci aglari (8/4 bit QAT, float, dogrusal), 3 gorev" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "KLASIK TARAMA BITTI" | tee -a "$LOG"
