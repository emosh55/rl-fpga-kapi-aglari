#!/usr/bin/env bash
# Swing-up esik deneyi (tani kosusunun devami, docs/swingup_sonuc.md): yuzdelik esikler ustanin dik durdugu bolgeye
# yigiliyor; esit aralikli (u) ve karma (m: K/2 yuzdelik + K/2 esit aralikli) esiklerle K=16 ayni olculer. Terminal kapansa da surer:
#   bash train/swingup_esik.sh       -> arka planda baslar;  izlemek: tail -f results/swingup_esik.out
# Her cesit (u, m) icin tohum 0-2: termometre uzerinde float MLP 16 gizli; kapi aglari 2x256 tau 8 ve 2x1024 tau 16
# (yuzdelik K=16'da secilen tau'lar). Yaklasik 45 dk (4090). Sonda ozet (results/swingup_esik_ozet.txt), commit, push.
set -e
cd "$(dirname "$0")/.."
if [ -z "$ESIK_ARKA" ]; then
    python -c "import difflogic, gymnasium, sys; sys.path.insert(0, 'train'); import swingup" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    [ -f data/states/swingup_expert_s0.npz ] && [ -f results/expert_swingup_s0.json ] || {
        echo "HATA: swing-up ustasi yok (once train/swingup_tarama.sh)"; exit 1; }
    if pgrep -f "train/pilot.py|train/klasik.py|train/termo_mlp.py" > /dev/null; then
        echo "HATA: hala calisan bir egitim var:"; pgrep -af "train/pilot.py|train/klasik.py|train/termo_mlp.py"; exit 1
    fi
    git pull -q --rebase --autostash
    python train/esik_duzgun.py swingup 16 || exit 1
    ESIK_ARKA=1 nohup bash "$0" > results/swingup_esik.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/swingup_esik.out"; exit 0
fi
set -o pipefail
LOG=results/swingup_esik.log
TMP=$(mktemp)
G=CartPoleSwingUp-v0
echo "SWING-UP ESIK basladi $(date '+%F %T')" | tee -a "$LOG"
r() {  # r <betik> <argumanlar...>
    echo "=== $* ===" | tee -a "$LOG"
    if ! python "train/$1" $G "${@:2}" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
for s in 0 1 2; do
    for e in u m; do
        [ -f "results/termo_mlp_swingup_H-16_k16${e}_s$s.json" ] || r termo_mlp.py --hidden 16 --k 16 --esik $e --seed $s
        [ -f "results/pilot_swingup_G-2x256_k16${e}_tau8_s$s.json" ]  || r pilot.py --k 16 --esik $e --layers 2 --width 256 --tau 8 --seed $s
        [ -f "results/pilot_swingup_G-2x1024_k16${e}_tau16_s$s.json" ] || r pilot.py --k 16 --esik $e --layers 2 --width 1024 --tau 16 --seed $s
    done
done
python - <<'PY' | tee -a "$LOG" | tee results/swingup_esik_ozet.txt
import glob, json, re, numpy as np
def tablo(baslik, desen):
    print(f"\n{baslik}")
    print("ag                              tohum  secim ort  test ort   min    0.90'i gecen")
    g = {}
    for f in sorted(glob.glob(desen)):
        d = json.load(open(f)); key = re.sub(r"_s\d+(?=$|_)", "", d["net_id"])
        sel = max(t.get("secim_norm", t.get("secim_ayrik_norm", -9)) for t in d["turlar"])
        g.setdefault(key, []).append((sel, d["test_norm"]))
    for k, v in sorted(g.items()):
        te = [x[1] for x in v]
        print(f"{k:<32}{len(v)}      {np.mean([x[0] for x in v]):.4f}     {np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
u = json.load(open("results/expert_swingup_s0.json"))
print(f"Swing-up esik deneyi (tohum 0-2, K=16), usta R {u['R_usta']:.1f}")
tablo("Termometre uzerinde float MLP 16 gizli (yuzdelik: H-16_k16, tani kosusundan):", "results/termo_mlp_swingup_H-16_k16*_s[012].json")
tablo("Kapi agi 2x256 tau 8 (yuzdelik satiri: swingup_tarama, tohum 0-2):", "results/pilot_swingup_G-2x256_k16*_tau8_s[012].json")
tablo("Kapi agi 2x1024 tau 16 (yuzdelik satiri: swingup_tarama, tohum 0-2):", "results/pilot_swingup_G-2x1024_k16*_tau16_s[012].json")
print("\nk16 = yuzdelik, k16u = esit aralikli, k16m = karma. Karsilastirma: 8 bit girisli MLP 16 b8 5/5 0.9998.")
PY
git add -A data results train
git commit -q -m "Swing-up esik deneyi: esit aralikli ve karma esiklerle MLP ve kapi aglari (tohum 0-2); results/swingup_esik_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "SWING-UP ESIK BITTI $(date '+%F %T')" | tee -a "$LOG"
