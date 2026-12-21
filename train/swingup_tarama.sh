#!/usr/bin/env bash
# Araba-sarkac SWING-UP (train/swingup.py, CartPoleSwingUp-v0; HIL ile ayni fizik) icin
# yeten en kucuk ogrenciler. Terminal kapansa da surer:
#   bash train/swingup_tarama.sh      -> arka planda baslar;  izlemek: tail -f results/swingup_tarama.out
# Adimlar (her biri, ciktisi zaten varsa atlanir):
#   1. PPO ustasi (train_experts.py CartPoleSwingUp-v0; bulut on denemesiyle ayni ayarlar, 2M adim, ~10-15 dk CPU)
#   2. usta durumlari + K=16 termometre esikleri (collect_thresholds.py); D=5 -> 80 bit, W=3
#   3. klasik ogrenciler (klasik.py): dogrusal, 8, 16, 32, 16x16; 8 bit, 4 bit, float; 5 tohum
#   4. kapi aglari (pilot.py, K=16): 2x64, 2x128 (tau 2/4/8), 2x256, 2x512 (tau 4/8/16), 2x1024 (tau 8/16/32);
#      tau YALNIZCA secim kumesiyle (tohum 0-2 ortalamasi) secilir, secilene tohum 3-4
#      (difflogic: ilk katman >= giris bitlerinin yarisi = 40, bu yuzden en kucugu 2x64)
#   5. ozet (results/swingup_tarama_ozet.txt), C dogrulamasi (check_c.py), commit, push.
# Gecme kurali oncekilerle ayni: 5 tohumun hepsi test norm >= 0.90. Yaklasik 2-3 saat (4090).
set -e
cd "$(dirname "$0")/.."
if [ -z "$SWING_ARKA" ]; then
    python -c "import difflogic, gymnasium, stable_baselines3, sys; sys.path.insert(0, 'train'); import swingup; gymnasium.make('CartPoleSwingUp-v0')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl' (ya da git pull yapilmadi: train/swingup.py yok)"; exit 1; }
    if pgrep -f "train/pilot.py|train/klasik.py|train/train_experts.py" > /dev/null || { [ -f results/swingup_tarama.pid ] && kill -0 "$(cat results/swingup_tarama.pid)" 2>/dev/null; }; then
        echo "HATA: hala calisan bir egitim var, bitmesini bekleyin:"; pgrep -af "train/pilot.py|train/klasik.py|train/train_experts.py"; exit 1
    fi
    git pull -q --rebase --autostash
    SWING_ARKA=1 nohup bash "$0" > results/swingup_tarama.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/swingup_tarama.out"; exit 0
fi
set -o pipefail
echo $$ > results/swingup_tarama.pid; trap 'rm -f results/swingup_tarama.pid' EXIT
LOG=results/swingup_tarama.log
TMP=$(mktemp)
G=CartPoleSwingUp-v0
echo "SWING-UP TARAMASI basladi $(date '+%F %T')" | tee -a "$LOG"

# 1. usta
if [ ! -f results/expert_swingup_s0.json ]; then
    echo "=== 1. usta ===" | tee -a "$LOG"
    python train/train_experts.py $G --seed 0 < /dev/null 2>&1 | tee -a "$LOG"
fi
python - <<'PY' | tee -a "$LOG"
import json; d = json.load(open("results/expert_swingup_s0.json"))
print(f"usta: R_usta {d['R_usta']:.1f} (std {d['R_usta_std']:.1f}), R_rastgele {d['R_rastgele']:.1f}")
assert d["R_usta"] >= 400, "usta zayif (bulutta 454.7 idi): DURDU"
PY
# 2. usta durumlari ve esikler
if [ ! -f data/states/swingup_expert_s0.npz ] || [ ! -f data/thresholds_swingup_k16.json ]; then
    echo "=== 2. usta durumlari ve esikler ===" | tee -a "$LOG"
    python train/collect_thresholds.py $G --k 16 < /dev/null 2>&1 | tee -a "$LOG"
fi

# 3. klasik ogrenciler
krun() {
    echo "=== klasik $* ===" | tee -a "$LOG"
    if ! python train/klasik.py $G "$@" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
kad() { local h=$1; [ -z "$h" ] && h=lin; echo "K-${h//,/x}_b$2_s$3"; }
for b in 8 4 0; do
    for h in lin 8 16 32 16,16; do [ "$h" = lin ] && h=""
        for s in 0 1 2 3 4; do [ -f "results/klasik_swingup_$(kad "$h" $b $s).json" ] || krun --hidden "$h" --bits $b --seed $s; done
    done
done
echo "3. KLASIK BITTI" | tee -a "$LOG"

# 4. kapi aglari
run() {  # run <genislik> <tau> <tohum>
    echo "=== kapi 2x$1 tau $2 tohum $3 ===" | tee -a "$LOG"
    if ! python train/pilot.py $G --k 16 --layers 2 --width "$1" --tau "$2" --seed "$3" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
have() { [ -f "results/pilot_swingup_G-2x$1_k16_tau$2_s$3.json" ]; }
IZGARA="64 2,4,8|128 2,4,8|256 4,8,16|512 4,8,16|1024 8,16,32"
IFS='|' read -ra CFG <<< "$IZGARA"
for c in "${CFG[@]}"; do read -r w taus <<< "$c"
    for t in ${taus//,/ }; do
        for s in 0 1 2; do have $w $t $s || run $w $t $s; done
    done
done
python - "$IZGARA" > results/tau_secimi_swingup.txt <<'PY'
import glob, json, re, sys, numpy as np
r = {}
for f in glob.glob("results/pilot_swingup_G-2x*_k16_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-2x(\d+)_k16_tau([\d.]+)_s(\d+)", d["net_id"])
    if m and int(m[3]) < 3:
        r.setdefault((int(m[1]), float(m[2])), []).append(max(t["secim_ayrik_norm"] for t in d["turlar"]))
for c in sys.argv[1].split("|"):
    w, taus = c.split()
    aday = [(np.mean(r[(int(w), float(t))]), float(t)) for t in taus.split(",") if len(r.get((int(w), float(t)), [])) == 3]
    print(w, f"{max(aday)[1]:g}")
PY
echo "Secilen tau (secim kumesi):" | tee -a "$LOG"; cat results/tau_secimi_swingup.txt | tee -a "$LOG"
while read -r w t; do
    for s in 3 4; do have $w $t $s || run $w $t $s; done
done < results/tau_secimi_swingup.txt

# 5. ozet ve dogrulama
python - <<'PY' | tee -a "$LOG" | tee results/swingup_tarama_ozet.txt
import glob, json, re, sys, collections, numpy as np
sys.path.insert(0, "gen"); import ref, gen_c
u = json.load(open("results/expert_swingup_s0.json"))
print(f"Swing-up (CartPoleSwingUp-v0), usta R {u['R_usta']:.1f}, rastgele {u['R_rastgele']:.1f}; test tohumlari 20000-20099")
print("\nKlasik ogrenciler (5 tohum):")
print("ag        bit  MAC   test ort   min    0.90'i gecen")
k = collections.defaultdict(list)
for f in glob.glob("results/klasik_swingup_K-*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"K-(.+)_b(\d)_s(\d)", d["net_id"])
    k[(m[1], int(m[2]))].append((d["test_norm"], d["macs"]))
sira = {"lin": 0, "8": 1, "16": 2, "32": 3, "16x16": 4}
for (h, b), v in sorted(k.items(), key=lambda x: (sira.get(x[0][0], 9), -x[0][1])):
    te = [x[0] for x in v]
    print(f"{h:<9} {b if b else 'float':<5}{v[0][1]:<6}{np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
sec = {int(l.split()[0]): float(l.split()[1]) for l in open("results/tau_secimi_swingup.txt")}
g = collections.defaultdict(list)
for f in glob.glob("results/pilot_swingup_G-2x*_k16_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-2x(\d+)_k16_tau([\d.]+)_s(\d+)", d["net_id"])
    if not m or sec.get(int(m[1])) != float(m[2]): continue
    net = ref.load_net(f"data/nets/swingup_{d['net_id']}.json")
    g[int(m[1])].append((d["test_norm"], sum(len(x) for x in gen_c.used_sets(net)[1:])))
print("\nKapi aglari (K=16, W=3, tau secim kumesiyle):")
print("ag       tau  tohum  test ort   min    0.90'i gecen  kullanilan kapi (ort)")
for w, v in sorted(g.items()):
    te = [x[0] for x in v]
    print(f"2x{w:<6} {sec[w]:>4g}  {len(v)}      {np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}"
          f"           {np.mean([x[1] for x in v]):.0f}")
ok = [(np.mean([x[1] for x in v]), w) for w, v in g.items() if len(v) == 5 and all(x[0] >= .9 for x in v)]
print("\nYeten en kucuk kapi agi: " + (f"2x{min(ok)[1]}, {min(ok)[0]:.0f} kapi" if ok else "yok (2x1024'e kadar)"))
PY
python gen/check_c.py data/nets/swingup_*.json 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC" || true
git add -A data results contract gen/out train ":!results/swingup_tarama.pid"
git commit -q -m "Swing-up taramasi: usta, klasik ogrenciler (5 tohum), kapi aglari 2x64-2x1024 (tau secim kumesiyle, 5 tohum); results/swingup_tarama_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "SWING-UP TARAMASI BITTI $(date '+%F %T')" | tee -a "$LOG"
