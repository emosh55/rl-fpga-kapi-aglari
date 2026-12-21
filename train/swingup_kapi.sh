#!/usr/bin/env bash
# Swing-up kapi agi deneyi (cozunurluk deneyinin devami, docs/swingup_sonuc.md): termometre uzerinde float MLP esit aralikli
# K=32'de geciyor (3/3, 0.98), K=64'te 0.995; en onemli boyut aci hizi (yalnizca o ince: 0.956). Kapi aglari ise K=64u'da
# bile en iyi 0.82 (2x1024 tau 16). Soru: kapi aginda kalan acik tau mu, derinlik mi, genislik mi, egitim suresi mi?
# Hepsi esit aralikli K=64 (W=10), tohum 0-2. Terminal kapansa da surer:
#   bash train/swingup_kapi.sh      -> arka planda baslar;  izlemek: tail -f results/swingup_kapi.out
#   D. tau: 2x1024 tau 4, 8, 32, 64 (16 cozunurluk deneyinde var)
#   E. derinlik: 3x1024, 4x1024 tau 16 ve 32
#   F. genislik: 2x2048 tau 16 ve 32
#   G. egitim: 2x1024 tau 16 --steps 20000 (4 kat)
#   H. yalnizca aci hizi ince: 2x1024 K=128b4 tau 16 (digerleri K=16u)
# Kosu basina ~20 s - 2 dk (4090), toplam ~30-45 dk. Sonda ozet (results/swingup_kapi_ozet.txt), commit, push.
set -e
cd "$(dirname "$0")/.."
if [ -z "$KAPI_ARKA" ]; then
    python -c "import difflogic, gymnasium, sys; sys.path.insert(0, 'train'); import swingup" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    [ -f data/thresholds_swingup_k64u.json ] && [ -f data/thresholds_swingup_k128b4.json ] || {
        echo "HATA: esik dosyalari yok (once train/swingup_cozunurluk.sh)"; exit 1; }
    if pgrep -f "train/pilot.py|train/klasik.py|train/termo_mlp.py" > /dev/null; then
        echo "HATA: hala calisan bir egitim var:"; pgrep -af "train/pilot.py|train/klasik.py|train/termo_mlp.py"; exit 1
    fi
    git pull -q --rebase --autostash
    KAPI_ARKA=1 nohup bash "$0" > results/swingup_kapi.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/swingup_kapi.out"; exit 0
fi
set -o pipefail
LOG=results/swingup_kapi.log
TMP=$(mktemp)
G=CartPoleSwingUp-v0
echo "SWING-UP KAPI basladi $(date '+%F %T')" | tee -a "$LOG"
r() {  # r <sonuc dosyasi> <argumanlar...>
    [ -f "results/$1" ] && return 0
    echo "=== ${*:2} ===" | tee -a "$LOG"
    if ! python train/pilot.py $G "${@:2}" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
P=results/pilot_swingup_G
for s in 0 1 2; do
    for t in 4 8 32 64; do r "pilot_swingup_G-2x1024_k64u_tau${t}_s$s.json" --k 64 --esik u --layers 2 --width 1024 --tau $t --seed $s; done
    for L in 3 4; do for t in 16 32; do
        r "pilot_swingup_G-${L}x1024_k64u_tau${t}_s$s.json" --k 64 --esik u --layers $L --width 1024 --tau $t --seed $s
    done; done
    for t in 16 32; do r "pilot_swingup_G-2x2048_k64u_tau${t}_s$s.json" --k 64 --esik u --layers 2 --width 2048 --tau $t --seed $s; done
    r "pilot_swingup_G-2x1024_k64u_tau16_st20000_s$s.json" --k 64 --esik u --layers 2 --width 1024 --tau 16 --steps 20000 --seed $s
    r "pilot_swingup_G-2x1024_k128b4_tau16_s$s.json" --k 128 --esik b4 --layers 2 --width 1024 --tau 16 --seed $s
done
python - <<'PY' | tee -a "$LOG" | tee results/swingup_kapi_ozet.txt
import glob, json, re, numpy as np
def tablo(baslik, adlar):
    print(f"\n{baslik}")
    print("ag                                 tohum  secim ort  test ort   min    0.90'i gecen")
    for ad in adlar:
        v = []
        for f in sorted(glob.glob(f"results/pilot_swingup_{ad}_s[012].json")):
            d = json.load(open(f))
            v.append((max(t.get("secim_norm", t.get("secim_ayrik_norm", -9)) for t in d["turlar"]), d["test_norm"]))
        if not v:
            print(f"{ad:<35}yok"); continue
        te = [x[1] for x in v]
        print(f"{ad:<35}{len(v)}      {np.mean([x[0] for x in v]):.4f}     {np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
u = json.load(open("results/expert_swingup_s0.json"))
print(f"Swing-up kapi agi deneyi (tohum 0-2, esit aralikli K=64 = W 10), usta R {u['R_usta']:.1f}")
tablo("D. tau, 2x1024:", [f"G-2x1024_k64u_tau{t}" for t in (4, 8, 16, 32, 64)])
tablo("E. derinlik:", [f"G-{L}x1024_k64u_tau{t}" for L in (3, 4) for t in (16, 32)])
tablo("F. genislik:", [f"G-2x2048_k64u_tau{t}" for t in (16, 32)])
tablo("G. egitim 4 kat:", ["G-2x1024_k64u_tau16_st20000"])
tablo("H. yalnizca aci hizi ince (K=128b4):", ["G-2x1024_k128b4_tau16"])
print("\nKarsilastirma: termometre uzerinde float MLP 16 gizli K=64u 3/3 0.995; 8 bit girisli MLP 16 b8 5/5 0.9998.")
PY
git add -A results train
git commit -q -m "Swing-up kapi agi deneyi: K=64u'da tau, derinlik, genislik, egitim suresi; aci hizi ince K=128b4 (tohum 0-2); results/swingup_kapi_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "SWING-UP KAPI BITTI $(date '+%F %T')" | tee -a "$LOG"
