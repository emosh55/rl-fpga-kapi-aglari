#!/usr/bin/env bash
# Pendubot (6 Nm): kapi aglarinda termometre araligi denemesi (docs/pendubot_sonuc.md, "Acik konu: kapi aglarinin
# termometre araligi"). Terminal kapansa da surer:
#   bash train/pendubot_kapi.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_kapi.out
# Bulgu: K=64u esikleri hiz boyutlarinda ustanin durumlarinin %0.5-%99.5 yuzdelik araligina yayiliyor; 6 Nm'de omuz hizi
#   esikleri [-2.4, 11.5] rad/s, durumlar -12'ye iniyor. Ogrencilerdeki olcek hatasinin kapi agi karsiligi olabilir.
# Bulutta (6 Nm deneme ustasi, tohum 0) termometre bitleri uzerinde float MLP 64: K=64u 0.62, 64t 0.48, 128u 0.51,
#   128t 0.74, 256t 0.96. Yani K=64 kodlamanin kendisi yetmiyor; tam aralikla K=256 (boyut basina ~8 bit) gerekiyor.
# A. Kodlama yetiyor mu: termometre bitleri uzerinde float MLP (train/termo_mlp.py, 64 gizli), K=64u / 128t / 256t, 3 tohum.
# B. Kapi aglari K=256t (tam aralik, 6 x 256 = 1536 giris biti; ilk katman >= 768 olmali): 2x1024 tau 16, 3x1024 ve
#    4x1024 tau 8 ve 16; 3 tohum.
# C. ozet (kullanilan kapi dahil) results/pendubot_kapi_ozet.txt, commit, push. C kodu denetimi bulutta yapilir.
# Kesilirse ayni komutla yeniden baslatin: biten egitimler atlanir.
set -e
cd "$(dirname "$0")/.."
BEKLE="train/pilot.py|train/klasik.py|train/train_experts.py|train/termo_mlp.py|train/swingup_.*\.sh|train/pendubot_(deneme|hassasiyet|olcek)"
if [ -z "$PK_ARKA" ]; then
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
    PK_ARKA=1 nohup bash "$0" > results/pendubot_kapi.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_kapi.out"; exit 0
fi
set -o pipefail
while pgrep -f "$BEKLE" > /dev/null; do
    echo "baska egitim suruyor, bekleniyor $(date '+%T')"; sleep 120
done
LOG=results/pendubot_kapi.log
TMP=$(mktemp)
G=PendubotT6-v0
echo "PENDUBOT KAPI basladi $(date '+%F %T')" | tee -a "$LOG"
[ -f data/thresholds_pendubot_t6_k128t.json ] && [ -f data/thresholds_pendubot_t6_k256t.json ] || \
    python train/esik_duzgun.py pendubot_t6 64 128 256 2>&1 | grep -E "K=(64|128|256)t" | tee -a "$LOG"

tm() {  # tm <K> <esik eki> <tohum>
    [ -f "results/termo_mlp_pendubot_t6_H-64_k$1$2_s$3.json" ] && return 0
    echo "=== A. termometre bitleri uzerinde float MLP 64, K=$1$2, tohum $3 ===" | tee -a "$LOG"
    if ! python train/termo_mlp.py $G --hidden 64 --k "$1" --esik "$2" --seed "$3" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"; grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
gr() {  # gr <katman> <genislik> <tau> <tohum>
    [ -f "results/pilot_pendubot_t6_G-$1x$2_k256t_tau$3_s$4.json" ] && return 0
    echo "=== B. kapi $1x$2 tau $3 tohum $4 (K=256t) ===" | tee -a "$LOG"
    if ! python train/pilot.py $G --k 256 --esik t --layers "$1" --width "$2" --tau "$3" --seed "$4" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"; grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
for s in 0 1 2; do tm 64 u $s; tm 128 t $s; tm 256 t $s; done
for s in 0 1 2; do
    gr 2 1024 16 $s; gr 3 1024 16 $s; gr 4 1024 16 $s; gr 3 1024 8 $s; gr 4 1024 8 $s
done

python - <<'PY' | tee -a "$LOG" | tee results/pendubot_kapi_ozet.txt
import glob, json, re, sys, collections, numpy as np
sys.path.insert(0, "gen"); import ref, gen_c
u = json.load(open("results/expert_pendubot_t6_s0.json"))
print(f"Pendubot 6 Nm kapi aglari ve termometre araligi (train/pendubot_kapi.sh), usta R {u['R_usta']:.1f}")
print("\nA. termometre bitleri uzerinde float MLP (64 gizli): kodlama yetiyor mu")
for e in ("k64u", "k128t", "k256t"):
    te = [json.load(open(f))["test_norm"] for f in sorted(glob.glob(f"results/termo_mlp_pendubot_t6_H-64_{e}_s*.json"))]
    if te:
        print(f"  {e:<6} test ort {np.mean(te):.4f}  min {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
print("\nB. kapi aglari (u = %0.5-%99.5 yuzdelik aralik, t = tam aralik; K=64u satirlari pendubot_hassasiyet kosusundan)")
print("ag        esik   tau  tohum  test ort   min    0.90'i gecen  kullanilan kapi (ort)")
g = collections.defaultdict(list)
for f in glob.glob("results/pilot_pendubot_t6_G-*_k*[ut]_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-(\d+)x(\d+)_k(\d+[ut])_tau([\d.]+)_s(\d)", d["net_id"])
    if m:
        g[(int(m[1]), int(m[2]), m[3], m[4])].append(d["net_id"])
for (L, w, e, t), ids in sorted(g.items(), key=lambda x: (x[0][1] * x[0][0], x[0][0], x[0][2], float(x[0][3]))):
    te = [json.load(open(f"results/pilot_pendubot_t6_{n}.json"))["test_norm"] for n in ids]
    try:
        kp = np.mean([sum(len(x) for x in gen_c.used_sets(ref.load_net(f"data/nets/pendubot_t6_{n}.json"))[1:]) for n in ids])
        kp = f"{kp:.0f}"
    except Exception:   # noqa: BLE001
        kp = "-"
    print(f"{L}x{w:<6} {e:<6} {t:>4}  {len(te)}      {np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}           {kp}")
print("\nKarsilastirma: 8 bit MLP 64 noron (--olcek max) 5/5 0.975, 960 MAC.")
PY
git add -A results/pendubot_kapi* results/pilot_pendubot_t6_* results/termo_mlp_pendubot_t6_* results/log.md \
    data/nets/pendubot_t6_* data/thresholds_pendubot_t6_* train 2>/dev/null || true
git commit -q -m "Pendubot 6 Nm kapi aglari: tam aralikli termometre (K=256t), termometre uzerinde MLP tanisi; results/pendubot_kapi_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "PENDUBOT KAPI BITTI $(date '+%F %T')" | tee -a "$LOG"
