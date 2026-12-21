#!/usr/bin/env bash
# Pendubot hassasiyet tanisi + yarisma tork siniriyla (6 Nm) tam kosu (docs/pendubot_sonuc.md'nin devami).
# Terminal kapansa da surer:
#   bash train/pendubot_hassasiyet.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_hassasiyet.out
# Bulgu (10 Nm deneme): float MLP 16 noron 5/5 geciyor, 8 bit MLP'lerin hicbiri gecmiyor (en iyi 64x64 0.59).
# Kaynak denetimi (double_pendulum 1e8544e): yarisma simulasyonu tork sinirini 6 Nm yapiyor (sim_parameters.py
#   set_torque_limit([6.0, 0.0])); 10 Nm parametre dosyasindaki motor siniriydi. Bu yuzden B, 6 Nm ile tam kosudur.
# A. Kaybi giris mi agirlik mi yaratiyor, kac bit yetiyor? (Pendubot-v0, 10 Nm, ayni usta, 5 tohum)
#      32x32: yalnizca giris 8 bit (agirlik float) | agirlik 8 bit, giris 16 | 12/12 | 16/16 | agirlik 16, giris 8
#      16   : 12/12 | 16/16
# B. PendubotT6-v0 (6 Nm): yeni usta (5M adim, basari < 0.80 ise B'nin ogrencileri atlanir), durumlar, esikler;
#      klasik ogrenciler 5 tohum: deneme kosusuyla ayni 11 ag + 32x32 12/12, 32x32 16/16, 16 16/16;
#      kapi aglari K=64u 2x1024, 3x1024, 4x1024 tau 16, 3 tohum.
# C. Yarisma simulatoru ayarlariyla yeniden oynatma (train/pendubot_yarisma.py: RK4 5 x 0.002 alt adim, x0 = 0,
#      yarismanin basari olcutu) -> results/pendubot_yarisma.txt
# D. ozet (results/pendubot_hassasiyet_ozet.txt), commit, push.
# Ogrenciler ISLEMCIDE ve paralel kosar (KDEV=cpu, ayni anda PAR = nproc/2, en cok 12): ekran karti baska bir is
# icin dolu olabilir (2026-11-26: baska proje %99 kullaniyordu, ogrenci egitimi 0.3 -> 5.7 dk). Kapi aglari ekran
# kartinda, ogrencilerle ayni anda arka planda. Kesilirse ayni komutla yeniden baslatin: biten egitimler atlanir.
set -e
cd "$(dirname "$0")/.."
BEKLE="train/pilot.py|train/klasik.py|train/train_experts.py|train/termo_mlp.py|train/swingup_.*\.sh|train/pendubot_deneme"
if [ -z "$PH_ARKA" ]; then
    export OMP_NUM_THREADS=${OMP_NUM_THREADS:-4}
    git pull -q --rebase --autostash
    python -c "import difflogic, gymnasium, stable_baselines3, sys; sys.path.insert(0, 'train'); import pendubot; gymnasium.make('PendubotT6-v0')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl' ve 'git pull --rebase --autostash'"; exit 1; }
    [ -f results/expert_pendubot_s0.json ] || { echo "HATA: Pendubot ustasi yok (once train/pendubot_deneme.sh)"; exit 1; }
    if pgrep -f "$BEKLE" > /dev/null; then
        echo "Not: calisan bir egitim var; bu kosu o bitince kendiliginden baslayacak."
    fi
    PH_ARKA=1 nohup bash "$0" > results/pendubot_hassasiyet.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_hassasiyet.out"; exit 0
fi
set -o pipefail
while pgrep -f "$BEKLE" > /dev/null; do
    echo "baska egitim suruyor, bekleniyor $(date '+%T')"; sleep 120
done
LOG=results/pendubot_hassasiyet.log
TMP=$(mktemp)
KILIT=$(mktemp)
KDEV=${KDEV:-cpu}
PAR=${PAR:-$(( $(nproc) / 2 ))}; [ "$PAR" -gt 12 ] && PAR=12; [ "$PAR" -lt 1 ] && PAR=1
echo "PENDUBOT HASSASIYET basladi $(date '+%F %T'); ogrenciler $KDEV, ayni anda $PAR egitim" | tee -a "$LOG"

kid() {  # kid <gorev adi> <gizli> <bit> <giris bit> <tohum>  -> sonuc dosyasi
    local h=$2; [ -z "$h" ] && h=lin; local ek=""
    if [ "$3" = 0 ]; then [ "$4" != 0 ] && ek="_i$4"; else [ "$4" != 8 ] && ek="_i$4"; fi
    echo "results/klasik_$1_K-${h//,/x}_b$3${ek}_s$5.json"
}
kad() { case $1 in Pendubot-v0) echo pendubot;; PendubotT6-v0) echo pendubot_t6;; *) echo "HATA: bilinmeyen gorev $1" >&2; return 1;; esac; }
kjob() {  # kjob <gorev> <gizli|lin> <bit> <giris bit> <tohum>: tek ogrenci, kendi gecici dosyasiyla (paralel calisir)
    local g=$1 h=$2 b=$3 i=$4 s=$5 ad t; [ "$h" = lin ] && h=""
    ad=$(kad "$g") || return 1
    [ -f "$(kid "$ad" "$h" "$b" "$i" "$s")" ] && return 0
    t=$(mktemp); local ib=(); [ "$i" != 0 ] && ib=(--in_bits "$i")
    local ok=0
    OMP_NUM_THREADS=1 python train/klasik.py "$g" --hidden "$h" --bits "$b" "${ib[@]}" --seed "$s" --device "$KDEV" \
        < /dev/null > "$t" 2>&1 || ok=1
    { flock 9; { echo "=== $g klasik gizli '$h' bit $b giris $i tohum $s ==="; cat "$t"; } >> "$LOG"; } 9> "$KILIT"
    if [ $ok = 0 ]; then
        echo "$g '${h:-lin}' b$b i$i s$s: $(grep -oE '"test_norm": [-0-9.]+' "$t"), $(grep -oE '"sure_dk": [0-9.]+' "$t")"
    else
        echo "HATA: $g '${h:-lin}' b$b i$i s$s egitimi durdu"; tail -20 "$t"
    fi
    rm -f "$t"; return $ok
}
export -f kjob kid kad; export LOG KDEV KILIT
kcalistir() {  # girdi satirlari: <gorev> <gizli|lin> <bit> <giris bit> <tohum>; PAR tanesi ayni anda
    xargs -P "$PAR" -L 1 bash -c 'kjob "$@"' _ || { echo "HATA: bir ogrenci egitimi durdu (yukarida)"; exit 1; }
}
grun() {  # grun <gorev> <gorev adi> <katman> <genislik> <tau> <tohum>
    [ -f "results/pilot_$2_G-$3x$4_k64u_tau$5_s$6.json" ] && return 0
    echo "=== $1 kapi $3x$4 tau $5 tohum $6 (K=64u) ===" | tee -a "$LOG"
    if ! python train/pilot.py "$1" --k 64 --esik u --layers "$3" --width "$4" --tau "$5" --seed "$6" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}

# A. hassasiyet (10 Nm)
for s in 0 1 2 3 4; do
    for c in "32,32 0 8" "32,32 8 16" "32,32 12 12" "32,32 16 16" "32,32 16 8" "16 12 12" "16 16 16"; do
        echo "Pendubot-v0 $c $s"
    done
done | kcalistir
echo "A. HASSASIYET BITTI" | tee -a "$LOG"

# B. 6 Nm (yarisma tork siniri)
T6=PendubotT6-v0
if [ ! -f results/expert_pendubot_t6_s0.json ]; then
    echo "=== B. 6 Nm usta ===" | tee -a "$LOG"
    python train/train_experts.py $T6 --seed 0 < /dev/null 2>&1 | tee -a "$LOG"
fi
if [ ! -f results/pendubot_t6_usta_basari.json ]; then
    python - <<'PY' | tee -a "$LOG"
import json, sys
sys.path.insert(0, "train")
import numpy as np, pendubot as pb
from collect_thresholds import load_expert, expert_probs
model, norm = load_expert("PendubotT6-v0", 0)
pol = lambda o: int(np.argmax(expert_probs(model, norm, o[None].astype(np.float32))[0]))
v = [pb.basari(pol, s, tmax=6.0) for s in range(20000, 20100)]
out = {"basari": sum(b for _, b in v) / len(v), "R_ort": float(np.mean([r for r, _ in v]))}
json.dump(out, open("results/pendubot_t6_usta_basari.json", "w"), indent=1)
print(f"6 Nm usta basari orani (son 2 s tepede): {out['basari']:.2f}, R {out['R_ort']:.1f}")
PY
fi
if python -c "import json, sys; sys.exit(0 if json.load(open('results/pendubot_t6_usta_basari.json'))['basari'] >= 0.8 else 1)"; then
    if [ ! -f data/states/pendubot_t6_expert_s0.npz ] || [ ! -f data/thresholds_pendubot_t6_k16.json ]; then
        python train/collect_thresholds.py $T6 --k 16 < /dev/null 2>&1 | tee -a "$LOG"
    fi
    [ -f data/thresholds_pendubot_t6_k64u.json ] || python train/esik_duzgun.py pendubot_t6 64 2>&1 | tee -a "$LOG"
    # kapi aglari ekran kartinda, ogrencilerle ayni anda (arka planda, sirayla)
    ( for s in 0 1 2; do grun $T6 pendubot_t6 2 1024 16 $s; grun $T6 pendubot_t6 3 1024 16 $s; grun $T6 pendubot_t6 4 1024 16 $s; done
      echo "B. 6 Nm KAPI BITTI" | tee -a "$LOG" ) &
    KAPI=$!
    for s in 0 1 2 3 4; do
        for c in "lin 8 8" "lin 4 8" "lin 0 0" "16 8 8" "32 8 8" "64 8 8" "32,32 8 8" "64,64 8 8" "16 0 0" "64 0 0" "32,32 0 0" \
                 "32,32 12 12" "32,32 16 16" "16 16 16"; do
            echo "$T6 $c $s"
        done
    done | kcalistir
    echo "B. 6 Nm KLASIK BITTI" | tee -a "$LOG"
    wait "$KAPI" || { echo "HATA: kapi aglari durdu (yukarida)"; exit 1; }
else
    echo "6 Nm usta zayif (basari < 0.80): B'nin ogrencileri atlandi" | tee -a "$LOG"
fi

# C. yarisma ayarlariyla yeniden oynatma
GOREVLER=Pendubot-v0; [ -f data/thresholds_pendubot_t6_k16.json ] && GOREVLER="Pendubot-v0 $T6"
echo "=== C. yarisma simulatoru ayarlariyla oynatma: $GOREVLER ===" | tee -a "$LOG"
python train/pendubot_yarisma.py $GOREVLER 2>&1 | tee -a "$LOG"

# D. ozet
python - <<'PY' | tee -a "$LOG" | tee results/pendubot_hassasiyet_ozet.txt
import glob, json, re, collections, numpy as np
def tablo(name, baslik):
    k = collections.defaultdict(list)
    for f in glob.glob(f"results/klasik_{name}_K-*.json"):
        d = json.load(open(f)); m = re.fullmatch(r"K-(.+)_b(\d+)(?:_i(\d+))?_s(\d)", d["net_id"])
        b = int(m[2]); i = int(m[3]) if m[3] else (8 if b else 0)
        k[(m[1], b, i)].append((d["test_norm"], d["macs"]))
    print(f"\n{baslik}")
    print("ag        agirlik  giris  MAC   tohum  test ort   min    0.90'i gecen")
    for (h, b, i), v in sorted(k.items(), key=lambda x: (x[0][0] != "lin", x[0][0], x[0][1] or 99, x[0][2] or 99)):
        te = [x[0] for x in v]
        print(f"{h:<9} {b if b else 'float':<8} {i if i else 'float':<6} {v[0][1]:<6}{len(v)}      {np.mean(te):.4f}   "
              f"{min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
    g = collections.defaultdict(list)
    for f in glob.glob(f"results/pilot_{name}_G-*_k64u_tau*_s*.json"):
        d = json.load(open(f)); m = re.fullmatch(r"G-(\dx\d+)_k64u_tau([\d.]+)_s(\d)", d["net_id"])
        g[(m[1], m[2])].append(d["test_norm"])
    if g:
        print("kapi aglari (K=64 esit aralikli):")
    for (w, t), te in sorted(g.items()):
        print(f"{w:<8} tau {t:<4} test ort {np.mean(te):.4f}  min {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
u = json.load(open("results/expert_pendubot_s0.json"))
print(f"Pendubot hassasiyet tanisi ve 6 Nm kosusu; 10 Nm usta R {u['R_usta']:.1f}, rastgele {u['R_rastgele']:.1f}")
tablo("pendubot", "A. Pendubot-v0 (10 Nm), butun ogrenciler (onceki kosu dahil):")
try:
    u6 = json.load(open("results/expert_pendubot_t6_s0.json")); b6 = json.load(open("results/pendubot_t6_usta_basari.json"))
    print(f"\nB. 6 Nm (yarisma tork siniri) usta R {u6['R_usta']:.1f}, rastgele {u6['R_rastgele']:.1f}, basari {b6['basari']:.2f}")
    tablo("pendubot_t6", "B. PendubotT6-v0 (6 Nm):")
except FileNotFoundError:
    print("\nB. 6 Nm: usta yok")
print("\nC. yarisma ayarlariyla oynatma: results/pendubot_yarisma.txt")
print(open("results/pendubot_yarisma.txt").read())
PY
git add -A results train data/klasik data/nets data/thresholds_pendubot_t6_* ":!results/*.pid" 2>/dev/null || git add -A results train data/klasik data/nets ":!results/*.pid"
git commit -q -m "Pendubot hassasiyet tanisi (giris/agirlik bitleri, 12/16 bit), 6 Nm (yarisma tork siniri) tam kosu, yarisma ayarlariyla oynatma; results/pendubot_hassasiyet_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "PENDUBOT HASSASIYET BITTI $(date '+%F %T')" | tee -a "$LOG"
