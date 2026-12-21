#!/usr/bin/env bash
# Pendubot deneme kosusu (zor gorev adayi; on tahmin docs/pendubot_tahmin.md). Terminal kapansa da surer:
#   bash train/pendubot_deneme.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_deneme.out
# Adimlar (her biri, ciktisi zaten varsa atlanir):
#   0. model parametreleri: train/pendubot_param.py (double_pendulum paketini ../double_pendulum'a klonlar, okur)
#   1. PPO ustasi (train_experts.py Pendubot-v0, 5M adim, CPU) + ustanin basari orani (son 2 s tepede)
#   2. usta durumlari, K=16 esikler (collect_thresholds.py) ve esit aralikli K=64 esikler (esik_duzgun.py)
#   3. klasik ogrenciler (klasik.py), 5 tohum: dogrusal 8 bit / 4 bit / float; 16, 32, 64, 32x32, 64x64 noron 8 bit;
#      16, 64, 32x32 noron float  (bulut on denemesi: 8 bit nicemleme bu gorevde belirgin zarar veriyor)
#   4. kapi aglari (pilot.py, K=64 esit aralikli, W=12): 2x1024, 3x1024, 4x1024 tau 16, tohum 0-2
#      (swing-up'ta yalnizca derin aglar gecti)
#   5. ozet (results/pendubot_deneme_ozet.txt), commit, push.
# Gecme kurali oncekilerle ayni: test norm >= 0.90. Yaklasik 2-3 saat.
set -e
cd "$(dirname "$0")/.."
if [ -z "$PB_ARKA" ]; then
    export OMP_NUM_THREADS=${OMP_NUM_THREADS:-4}
    python -c "import difflogic, gymnasium, stable_baselines3, sys; sys.path.insert(0, 'train'); import pendubot" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl' (ya da git pull yapilmadi: train/pendubot.py yok)"; exit 1; }
    if pgrep -f "train/pilot.py|train/klasik.py|train/train_experts.py|train/termo_mlp.py|train/swingup_.*\.sh" > /dev/null; then
        echo "Not: calisan bir egitim var; bu kosu o bitince kendiliginden baslayacak."
    fi
    git pull -q --rebase --autostash
    PB_ARKA=1 nohup bash "$0" > results/pendubot_deneme.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_deneme.out"; exit 0
fi
set -o pipefail
while pgrep -f "train/pilot.py|train/klasik.py|train/train_experts.py|train/termo_mlp.py|train/swingup_.*\.sh" > /dev/null; do
    echo "baska egitim suruyor, bekleniyor $(date '+%T')"; sleep 120
done
git pull -q --rebase --autostash
LOG=results/pendubot_deneme.log
TMP=$(mktemp)
G=Pendubot-v0
echo "PENDUBOT DENEME basladi $(date '+%F %T')" | tee -a "$LOG"

# 0. parametreler
if [ ! -f data/pendubot_param.json ]; then
    echo "=== 0. model parametreleri ===" | tee -a "$LOG"
    python train/pendubot_param.py 2>&1 | tee -a "$LOG"
fi
python -c "import json; d = json.load(open('data/pendubot_param.json')); print('parametreler:', d['kaynak'], 'tork siniri', d['tmax'])" | tee -a "$LOG"

# 1. usta
if [ ! -f results/expert_pendubot_s0.json ]; then
    echo "=== 1. usta ===" | tee -a "$LOG"
    python train/train_experts.py $G --seed 0 < /dev/null 2>&1 | tee -a "$LOG"
fi
if [ ! -f results/pendubot_usta_basari.json ]; then
    python - <<'PY' | tee -a "$LOG"
import json, sys
sys.path.insert(0, "train")
import numpy as np, pendubot as pb
from collect_thresholds import load_expert, expert_probs
model, norm = load_expert("Pendubot-v0", 0)
pol = lambda o: int(np.argmax(expert_probs(model, norm, o[None].astype(np.float32))[0]))
v = [pb.basari(pol, s) for s in range(20000, 20100)]
out = {"basari": sum(b for _, b in v) / len(v), "R_ort": float(np.mean([r for r, _ in v]))}
json.dump(out, open("results/pendubot_usta_basari.json", "w"), indent=1)
print(f"usta basari orani (son 2 s tepede, test 20000-20099): {out['basari']:.2f}, R {out['R_ort']:.1f}")
PY
fi
python - <<'PY' | tee -a "$LOG"
import json; d = json.load(open("results/expert_pendubot_s0.json")); b = json.load(open("results/pendubot_usta_basari.json"))
print(f"usta: R_usta {d['R_usta']:.1f} (std {d['R_usta_std']:.1f}), R_rastgele {d['R_rastgele']:.1f}, basari {b['basari']:.2f}")
assert b["basari"] >= 0.8, "usta zayif (basari < 0.80): DURDU, sonucu inceleyin"
PY

# 2. durumlar ve esikler
if [ ! -f data/states/pendubot_expert_s0.npz ] || [ ! -f data/thresholds_pendubot_k16.json ]; then
    echo "=== 2. usta durumlari ve esikler ===" | tee -a "$LOG"
    python train/collect_thresholds.py $G --k 16 < /dev/null 2>&1 | tee -a "$LOG"
fi
[ -f data/thresholds_pendubot_k64u.json ] || python train/esik_duzgun.py pendubot 64 2>&1 | tee -a "$LOG"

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
for s in 0 1 2 3 4; do
    for hb in "lin 8" "lin 4" "lin 0" "16 8" "32 8" "64 8" "32,32 8" "64,64 8" "16 0" "64 0" "32,32 0"; do read -r h b <<< "$hb"; [ "$h" = lin ] && h=""
        [ -f "results/klasik_pendubot_$(kad "$h" $b $s).json" ] || krun --hidden "$h" --bits $b --seed $s
    done
done
echo "3. KLASIK BITTI" | tee -a "$LOG"

# 4. kapi aglari
grun() {
    [ -f "results/pilot_pendubot_G-$1x$2_k64u_tau$3_s$4.json" ] && return 0
    echo "=== kapi $1x$2 tau $3 tohum $4 (K=64u) ===" | tee -a "$LOG"
    if ! python train/pilot.py $G --k 64 --esik u --layers "$1" --width "$2" --tau "$3" --seed "$4" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
for s in 0 1 2; do grun 2 1024 16 $s; grun 3 1024 16 $s; grun 4 1024 16 $s; done

# 5. ozet
python - <<'PY' | tee -a "$LOG" | tee results/pendubot_deneme_ozet.txt
import glob, json, re, collections, numpy as np
u = json.load(open("results/expert_pendubot_s0.json")); b = json.load(open("results/pendubot_usta_basari.json"))
p = json.load(open("data/pendubot_param.json"))
print(f"Pendubot (Pendubot-v0), parametreler: {p['kaynak']}, tork siniri {p['tmax']} Nm")
print(f"usta R {u['R_usta']:.1f}, rastgele {u['R_rastgele']:.1f}, usta basari {b['basari']:.2f}; test tohumlari 20000-20099")
print("\nKlasik ogrenciler (5 tohum):")
print("ag        bit   MAC   test ort   min    0.90'i gecen")
k = collections.defaultdict(list)
for f in glob.glob("results/klasik_pendubot_K-*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"K-(.+)_b(\d)_s(\d)", d["net_id"])
    k[(m[1], int(m[2]))].append((d["test_norm"], d["macs"]))
sira = {"lin": 0, "16": 1, "32": 2, "64": 3, "32x32": 4, "64x64": 5}
for (h, bt), v in sorted(k.items(), key=lambda x: (sira.get(x[0][0], 9), -x[0][1])):
    te = [x[0] for x in v]
    print(f"{h:<9} {bt if bt else 'float':<6}{v[0][1]:<6}{np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
print("\nKapi aglari (K=64 esit aralikli, W=12, 3 tohum):")
g = collections.defaultdict(list)
for f in glob.glob("results/pilot_pendubot_G-*_k64u_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-(\dx\d+)_k64u_tau([\d.]+)_s(\d)", d["net_id"])
    g[(m[1], m[2])].append(d["test_norm"])
for (w, t), te in sorted(g.items()):
    print(f"{w:<8} tau {t:<4} test ort {np.mean(te):.4f}  min {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
lin = [x[0] for (h, _), v in k.items() if h == "lin" for x in v]
gec = lambda bits: [h for (h, bt), v in k.items() if h != "lin" and bt == bits and len(v) == 5 and all(x[0] >= .9 for x in v)]
print(f"\nDogrusal hic gecmez: {'EVET' if lin and max(lin) < .9 else 'HAYIR'}; 5/5 gecen float MLP: {gec(0) or 'yok'}; "
      f"5/5 gecen 8 bit MLP: {gec(8) or 'yok'}")
PY
git add -A data/pendubot_param.json data/nets data/klasik data/thresholds_pendubot_* results train ":!results/*.pid"
git commit -q -m "Pendubot deneme kosusu: parametreler, usta, klasik ogrenciler (5 tohum), kapi aglari K64u; results/pendubot_deneme_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "PENDUBOT DENEME BITTI $(date '+%F %T')" | tee -a "$LOG"
