#!/usr/bin/env bash
# Pendubot (6 Nm): kapi aglarini buyutme denemesi (pendubot_kapi.sh'nin devami, docs/pendubot_sonuc.md).
# Terminal kapansa da surer:
#   bash train/pendubot_kapi2.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_kapi2.out
# Bulgu (59c884b): K=256t ile de kapi aglari gecmiyor (en iyi 3x1024 tau 8 0.44, 4000 kapiya kadar). Yumusak ve ayrik
#   secim puani birbirine yakin, egitim kaybi DAgger verisi buyudukce 0.43'ten 0.63'e cikiyor: ag veriyi sigdiramiyor
#   (ayriklastirma kaybi degil). Termometre uzerinde float MLP K=256t'de 0.92 (2/3), yani kodlama da sinirda.
# A. termometre uzerinde float MLP 64, K=512t, 3 tohum (kodlama inceldikce yetiyor mu).
# B. kapi aglari K=256t tau 8, 3 tohum: 4x1024 4 kat egitim (--steps 20000), 4x2048, 6x1024, 8x1024 (en cok ~8200 kapi;
#    XC7Z010'a sigma siniri yakininda).
# C. ozet results/pendubot_kapi2_ozet.txt (pendubot_kapi satirlari dahil), commit, push.
# On tahmin (kosudan once): hicbir yapilandirma 3/3 gecmez, en iyi ortalama 0.70'in altinda kalir; K=512t MLP
#   ortalamasi K=256t'ninkinden (0.92) dusuk olmaz.
set -e
cd "$(dirname "$0")/.."
BEKLE="train/pilot.py|train/klasik.py|train/train_experts.py|train/termo_mlp.py|train/swingup_.*\.sh|train/pendubot_(deneme|hassasiyet|olcek|kapi)\.sh"
if [ -z "$PK2_ARKA" ]; then
    git pull -q --rebase --autostash
    python -c "import difflogic, gymnasium, sys; sys.path.insert(0, 'train'); import pendubot; gymnasium.make('PendubotT6-v0')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl' ve 'git pull --rebase --autostash'"; exit 1; }
    grep -q '"t", Tt' train/esik_duzgun.py || { echo "HATA: train/esik_duzgun.py eski (git pull calismadi mi?)"; exit 1; }
    for f in results/expert_pendubot_t6_s0.json data/states/pendubot_t6_expert_s0.npz data/thresholds_pendubot_t6_k16.json; do
        [ -f "$f" ] || { echo "HATA: $f yok"; exit 1; }
    done
    if pgrep -f "$BEKLE" > /dev/null; then
        echo "Not: calisan bir egitim var; bu kosu o bitince kendiliginden baslayacak."
    fi
    PK2_ARKA=1 nohup bash "$0" > results/pendubot_kapi2.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_kapi2.out"; exit 0
fi
set -o pipefail
while pgrep -f "$BEKLE" > /dev/null; do
    echo "baska egitim suruyor, bekleniyor $(date '+%T')"; sleep 120
done
LOG=results/pendubot_kapi2.log
TMP=$(mktemp)
G=PendubotT6-v0
echo "PENDUBOT KAPI2 basladi $(date '+%F %T')" | tee -a "$LOG"
[ -f data/thresholds_pendubot_t6_k256t.json ] && [ -f data/thresholds_pendubot_t6_k512t.json ] || \
    python train/esik_duzgun.py pendubot_t6 64 128 256 512 2>&1 | grep -E "K=(256|512)t" | tee -a "$LOG"

tm() {  # tm <K> <esik eki> <tohum>
    [ -f "results/termo_mlp_pendubot_t6_H-64_k$1$2_s$3.json" ] && return 0
    echo "=== A. termometre bitleri uzerinde float MLP 64, K=$1$2, tohum $3 ===" | tee -a "$LOG"
    if ! python train/termo_mlp.py $G --hidden 64 --k "$1" --esik "$2" --seed "$3" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"; grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
gr() {  # gr <katman> <genislik> <tau> <tohum> <adim>
    local ek=""; [ "$5" != 5000 ] && ek="_st$5"
    [ -f "results/pilot_pendubot_t6_G-$1x$2_k256t_tau$3_s$4$ek.json" ] && return 0
    echo "=== B. kapi $1x$2 tau $3 tohum $4 adim $5 (K=256t) ===" | tee -a "$LOG"
    if ! python train/pilot.py $G --k 256 --esik t --layers "$1" --width "$2" --tau "$3" --seed "$4" --steps "$5" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"; grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
for s in 0 1 2; do tm 512 t $s; done
for s in 0 1 2; do
    gr 4 2048 8 $s 5000; gr 6 1024 8 $s 5000; gr 8 1024 8 $s 5000; gr 4 1024 8 $s 20000
done

python - <<'PY' | tee -a "$LOG" | tee results/pendubot_kapi2_ozet.txt
import glob, json, re, sys, collections, numpy as np
sys.path.insert(0, "gen"); import ref, gen_c
u = json.load(open("results/expert_pendubot_t6_s0.json"))
print(f"Pendubot 6 Nm kapi aglari: buyutme (train/pendubot_kapi2.sh, pendubot_kapi satirlari dahil), usta R {u['R_usta']:.1f}")
print("\nA. termometre bitleri uzerinde float MLP (64 gizli): kodlama yetiyor mu")
for e in ("k64u", "k128t", "k256t", "k512t"):
    te = [json.load(open(f))["test_norm"] for f in sorted(glob.glob(f"results/termo_mlp_pendubot_t6_H-64_{e}_s*.json"))]
    if te:
        print(f"  {e:<6} test ort {np.mean(te):.4f}  min {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
print("\nB. kapi aglari (u = %0.5-%99.5 yuzdelik aralik, t = tam aralik; K=64u satirlari pendubot_hassasiyet kosusundan)")
print("ag        esik   tau  adim   tohum  test ort   min    0.90'i gecen  kullanilan kapi (ort)")
g = collections.defaultdict(list)
for f in glob.glob("results/pilot_pendubot_t6_G-*_k*[ut]_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-(\d+)x(\d+)_k(\d+[ut])_tau([\d.]+)_s(\d)(?:_st(\d+))?", d["net_id"])
    if m:
        g[(int(m[1]), int(m[2]), m[3], m[4], int(m[6] or 5000))].append(d["net_id"])
for (L, w, e, t, st), ids in sorted(g.items(), key=lambda x: (x[0][1] * x[0][0], x[0][0], x[0][2], float(x[0][3]), x[0][4])):
    te = [json.load(open(f"results/pilot_pendubot_t6_{n}.json"))["test_norm"] for n in ids]
    try:
        kp = np.mean([sum(len(x) for x in gen_c.used_sets(ref.load_net(f"data/nets/pendubot_t6_{n}.json"))[1:]) for n in ids])
        kp = f"{kp:.0f}"
    except Exception:   # noqa: BLE001
        kp = "-"
    print(f"{L}x{w:<6} {e:<6} {t:>4}  {st:<6} {len(te)}      {np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}           {kp}")
print("\nKarsilastirma: 8 bit MLP 64 noron (--olcek max) 5/5 0.975, 960 MAC.")
PY
git add -A results/pendubot_kapi2* results/pilot_pendubot_t6_* results/termo_mlp_pendubot_t6_* results/log.md \
    data/nets/pendubot_t6_* data/thresholds_pendubot_t6_* train 2>/dev/null || true
git commit -q -m "Pendubot 6 Nm kapi aglari buyutme: 4x2048, 6x1024, 8x1024, 4x1024 4 kat egitim (K=256t), K=512t MLP; results/pendubot_kapi2_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "PENDUBOT KAPI2 BITTI $(date '+%F %T')" | tee -a "$LOG"
