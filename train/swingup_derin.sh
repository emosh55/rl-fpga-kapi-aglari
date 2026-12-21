#!/usr/bin/env bash
# Swing-up derin kapi aglari (swingup_kapi.sh'in devami, docs/swingup_sonuc.md): K=64u'da 2 katman hic gecmedi
# (en iyi 2x1024 tau 8, 0.87), 3x1024 tau 16 ise 3/3 gecti (0.98). Soru: yeten EN KUCUK derin ag hangisi, 5 tohumda
# tutuyor mu? Hepsi esit aralikli K=64 (W=10). Terminal kapansa da surer:
#   bash train/swingup_derin.sh      -> arka planda baslar;  izlemek: tail -f results/swingup_derin.out
#   I. 3x256, 3x512, 4x256, 4x512 (tau 8 ve 16), 3x1024 tau 8; tohum 0-2
#   J. her ag icin tau YALNIZCA secim kumesiyle (tohum 0-2 ortalamasi) secilir, secilene tohum 3-4
#      (3x1024 icin aday tau 8 ve 16; 16'nin tohum 0-2'si swingup_kapi.sh'ten)
#   K. ozet: kullanilan kapi sayisi dahil (results/swingup_derin_ozet.txt), C dogrulamasi, commit, push
#      (bu kez data/nets de eklenir; swingup_kapi.sh'in aglari da)
# Kosu basina ~30 s - 2 dk (4090), toplam ~30-50 dk.
set -e
cd "$(dirname "$0")/.."
if [ -z "$DERIN_ARKA" ]; then
    python -c "import difflogic, gymnasium, sys; sys.path.insert(0, 'train'); import swingup" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    [ -f data/thresholds_swingup_k64u.json ] || { echo "HATA: data/thresholds_swingup_k64u.json yok"; exit 1; }
    if pgrep -f "train/pilot.py|train/klasik.py|train/termo_mlp.py|train/train_experts.py" > /dev/null; then
        echo "HATA: hala calisan bir egitim var:"; pgrep -af "train/pilot.py|train/klasik.py|train/termo_mlp.py|train/train_experts.py"; exit 1
    fi
    git pull -q --rebase --autostash
    DERIN_ARKA=1 nohup bash "$0" > results/swingup_derin.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/swingup_derin.out"; exit 0
fi
set -o pipefail
LOG=results/swingup_derin.log
TMP=$(mktemp)
G=CartPoleSwingUp-v0
echo "SWING-UP DERIN basladi $(date '+%F %T')" | tee -a "$LOG"
r() {  # r <katman> <genislik> <tau> <tohum>
    [ -f "results/pilot_swingup_G-$1x$2_k64u_tau$3_s$4.json" ] && return 0
    echo "=== $1x$2 tau $3 tohum $4 ===" | tee -a "$LOG"
    if ! python train/pilot.py $G --k 64 --esik u --layers "$1" --width "$2" --tau "$3" --seed "$4" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
AGLAR="3 256|3 512|4 256|4 512|3 1024"
IFS='|' read -ra CFG <<< "$AGLAR"
for s in 0 1 2; do
    for c in "${CFG[@]}"; do read -r L w <<< "$c"; for t in 8 16; do r $L $w $t $s; done; done
done
python - "$AGLAR" > results/tau_secimi_swingup_derin.txt <<'PY'
import json, sys, numpy as np
for c in sys.argv[1].split("|"):
    L, w = c.split()
    aday = []
    for t in (8, 16):
        v = [max(x["secim_ayrik_norm"] for x in json.load(open(f"results/pilot_swingup_G-{L}x{w}_k64u_tau{t}_s{s}.json"))["turlar"])
             for s in range(3)]
        aday.append((np.mean(v), t))
    print(L, w, max(aday)[1])
PY
echo "Secilen tau (secim kumesi):" | tee -a "$LOG"; cat results/tau_secimi_swingup_derin.txt | tee -a "$LOG"
while read -r L w t; do for s in 3 4; do r $L $w $t $s; done; done < results/tau_secimi_swingup_derin.txt

python - <<'PY' | tee -a "$LOG" | tee results/swingup_derin_ozet.txt
import json, sys, numpy as np
sys.path.insert(0, "gen"); import ref, gen_c
u = json.load(open("results/expert_swingup_s0.json"))
print(f"Swing-up derin kapi aglari (K=64u, W=10), usta R {u['R_usta']:.1f}; tau secim kumesiyle, secilene 5 tohum")
print("ag        tau  tohum  test ort   min    0.90'i gecen  kullanilan kapi (ort)")
sat = []
for l in open("results/tau_secimi_swingup_derin.txt"):
    L, w, t = l.split()
    te, kp = [], []
    for s in range(5):
        nid = f"G-{L}x{w}_k64u_tau{t}_s{s}"
        te.append(json.load(open(f"results/pilot_swingup_{nid}.json"))["test_norm"])
        net = ref.load_net(f"data/nets/swingup_{nid}.json")
        kp.append(sum(len(x) for x in gen_c.used_sets(net)[1:]))
    gec = sum(x >= .9 for x in te)
    sat.append((np.mean(kp), f"{L}x{w}", gec))
    print(f"{L}x{w:<6} {t:>4}  5      {np.mean(te):.4f}   {min(te):.4f}  {gec}/5           {np.mean(kp):.0f}")
ok = [x for x in sat if x[2] == 5]
print("\nYeten en kucuk derin kapi agi: " + (f"{min(ok)[1]}, {min(ok)[0]:.0f} kapi" if ok else "yok"))
print("Karsilastirma: 2 katman K=64u en iyi 2x1024 tau 8 0.87 (0/3); 16 noron 8 bit MLP 5/5 0.9998 (112 MAC).")
PY
python gen/check_c.py data/nets/swingup_G-*k64u*.json 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC" || true
git add -A results train data/nets ":!results/swingup_derin.pid"
git commit -q -m "Swing-up derin kapi aglari: 3x/4x 256-1024 K=64u, tau secim kumesiyle, 5 tohum; data/nets (kapi deneyi dahil); results/swingup_derin_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "SWING-UP DERIN BITTI $(date '+%F %T')" | tee -a "$LOG"
