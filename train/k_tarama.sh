#!/usr/bin/env bash
# Termometre cozunurlugu K, kapi aglarini gereksiz buyutuyor mu? Terminal kapansa da surer:
#   bash train/k_tarama.sh       -> arka planda baslar;  izlemek: tail -f results/k_tarama.out
# K=16 sonuclari zaten var (5 tohum). Burada K=4, 8 (uc gorev) ve K=32 (LunarLander) denenir:
#   CartPole  K=4: 2x8, 2x16, 2x32   K=8: 2x16, 2x32                  tau 1/2/3
#   Acrobot   K=4: 2x12, 2x24, 2x48  K=8: 2x24, 2x48                  tau 1/2/3
#   LunarLander K=4 ve K=8: 2x64, 2x128 (tau 2/4/8), 2x256 (tau 4/8/16);  K=32: 2x128, 2x256
# (difflogic: ilk katman genisligi >= giris bitlerinin yarisi; bu yuzden K=32'de LunarLander en az 2x128.)
# Her (gorev, K, ag) icin tau YALNIZCA secim kumesine gore (tohum 0-2 ortalamasi) secilir, secilene tohum 3-4.
# Kelime sayisi W = tavan(D*K/32): K kuculurse FPGA iletisimi de kisalir (W=1 ~410 ns, W=2 ~631, W=4 ~1051).
# Sonda tablo (kullanilan kapi ve W dahil), ref ve C dogrulamasi, commit, push. Yaklasik 1.5-2 saat.
set -e
cd "$(dirname "$0")/.."
if [ -z "$K_TARAMA_ARKA" ]; then
    python -c "import difflogic, gymnasium; gymnasium.make('LunarLander-v3')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    for n in cartpole acrobot lunarlander; do
        [ -f "data/states/${n}_expert_s0.npz" ] && [ -f "results/expert_${n}_s0.json" ] || {
            echo "HATA: $n icin usta durumlari yok (data/states/${n}_expert_s0.npz)"; exit 1; }
    done
    if pgrep -f "train/pilot.py|train/klasik.py" > /dev/null || { [ -f results/k_tarama.pid ] && kill -0 "$(cat results/k_tarama.pid)" 2>/dev/null; }; then
        echo "HATA: hala calisan bir egitim var, bitmesini bekleyin:"; pgrep -af "train/pilot.py|train/klasik.py"; exit 1
    fi
    git pull -q --rebase --autostash
    python train/esik_k.py 4 8 32 || exit 1
    K_TARAMA_ARKA=1 nohup bash "$0" > results/k_tarama.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/k_tarama.out"; exit 0
fi
set -o pipefail
echo $$ > results/k_tarama.pid; trap 'rm -f results/k_tarama.pid' EXIT
LOG=results/k_tarama.log
TMP=$(mktemp)
declare -A GOREV=([cartpole]=CartPole-v1 [acrobot]=Acrobot-v1 [lunarlander]=LunarLander-v3)
run() {  # run <ad> <K> <genislik> <tau> <tohum>
    echo "=== $* ===" | tee -a "$LOG"
    if ! python train/pilot.py "${GOREV[$1]}" --k "$2" --layers 2 --width "$3" --tau "$4" --seed "$5" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
have() { [ -f "results/pilot_$1_G-2x$3_k$2_tau$4_s$5.json" ]; }
# ad K genislik tau-listesi
IZGARA="cartpole 4 8 1,2,3|cartpole 4 16 1,2,3|cartpole 4 32 1,2,3|cartpole 8 16 1,2,3|cartpole 8 32 1,2,3
|acrobot 4 12 1,2,3|acrobot 4 24 1,2,3|acrobot 4 48 1,2,3|acrobot 8 24 1,2,3|acrobot 8 48 1,2,3
|lunarlander 4 64 2,4,8|lunarlander 4 128 2,4,8|lunarlander 4 256 4,8,16
|lunarlander 8 64 2,4,8|lunarlander 8 128 2,4,8|lunarlander 8 256 4,8,16
|lunarlander 32 128 2,4,8|lunarlander 32 256 4,8,16"
IZGARA=$(echo "$IZGARA" | tr -d '\n')
IFS='|' read -ra CFG <<< "$IZGARA"
for c in "${CFG[@]}"; do read -r n K w taus <<< "$c"
    for t in ${taus//,/ }; do
        for s in 0 1 2; do have $n $K $w $t $s || run $n $K $w $t $s; done
    done
done
# tau secimi: (gorev, K, genislik) basina, secim kumesi skorunun tohum 0-2 ortalamasi (test kullanilmaz)
python - "$IZGARA" > results/tau_secimi_k_tarama.txt <<'PY'
import glob, json, re, sys, collections, numpy as np
r = collections.defaultdict(dict)
for f in glob.glob("results/pilot_*_G-2x*_k*_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-2x(\d+)_k(\d+)_tau([\d.]+)_s(\d+)", d["net_id"])
    if m and int(m[4]) < 3:
        n = f.split("pilot_")[1].split("_G-")[0]
        r[(n, int(m[2]), int(m[1]))].setdefault(float(m[3]), []).append(max(t["secim_ayrik_norm"] for t in d["turlar"]))
for c in sys.argv[1].split("|"):
    n, K, w, taus = c.split()
    aday = [(np.mean(r[(n, int(K), int(w))][float(t)]), float(t)) for t in taus.split(",")
            if len(r[(n, int(K), int(w))].get(float(t), [])) == 3]
    print(n, K, w, f"{max(aday)[1]:g}")
PY
echo "Secilen tau (secim kumesi):" | tee -a "$LOG"; cat results/tau_secimi_k_tarama.txt | tee -a "$LOG"
while read -r n K w t; do
    for s in 3 4; do have $n $K $w $t $s || run $n $K $w $t $s; done
done < results/tau_secimi_k_tarama.txt
python - <<'PY' | tee -a "$LOG" | tee results/k_tarama_ozet.txt
import glob, json, re, sys, collections, numpy as np
sys.path.insert(0, "gen"); import ref, gen_c
D = {"cartpole": 4, "acrobot": 6, "lunarlander": 8}
sec = {}
for line in open("results/tau_secimi_k_tarama.txt"):
    n, K, w, t = line.split(); sec[(n, int(K), int(w))] = float(t)
# K=16 karsilastirmasi: daha once 5 tohumda secilmis tau'lar (tau_sec.py / lunar_tarama)
sec16 = {("cartpole", 16, 32): 3, ("cartpole", 16, 64): 3, ("cartpole", 16, 128): 2,
         ("acrobot", 16, 48): 3, ("acrobot", 16, 64): 2, ("acrobot", 16, 128): 2,
         ("lunarlander", 16, 64): 4, ("lunarlander", 16, 128): 4, ("lunarlander", 16, 256): 8}
sec.update(sec16)
g = collections.defaultdict(list)
for f in glob.glob("results/pilot_*_G-2x*_k*_tau*_s*.json"):
    d = json.load(open(f)); m = re.fullmatch(r"G-2x(\d+)_k(\d+)_tau([\d.]+)_s(\d+)", d["net_id"])
    if not m: continue
    n = f.split("pilot_")[1].split("_G-")[0]; key = (n, int(m[2]), int(m[1]))
    if sec.get(key) != float(m[3]): continue
    net = ref.load_net(f"data/nets/{n}_{d['net_id']}.json")
    kapi = sum(len(x) for x in gen_c.used_sets(net)[1:])
    g[key].append((int(m[4]), d["test_norm"], kapi))
print("gorev        K   ag      tau  W  tohum  test ort   min    0.90'i gecen  kapi(ort)")
for (n, K, w), v in sorted(g.items()):
    te = [x[1] for x in v]
    print(f"{n:<12} {K:<3} 2x{w:<5} {sec[(n, K, w)]:>4g}  {(D[n] * K + 31) // 32}  {len(v)}      {np.mean(te):.4f}   "
          f"{min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}           {np.mean([x[2] for x in v]):.0f}")
print("\nHer gorev ve K icin 5 tohumun hepsinde 0.90'i gecen en kucuk ag (kullanilan kapiya gore):")
for n in D:
    for K in (4, 8, 16, 32):
        ok = [(np.mean([x[2] for x in v]), w) for (nn, KK, w), v in g.items()
              if nn == n and KK == K and len(v) == 5 and all(x[1] >= .9 for x in v)]
        if any(KK == K and nn == n for (nn, KK, _) in g):
            print(f"  {n:<12} K={K:<3} W={(D[n] * K + 31) // 32}: " + (f"2x{min(ok)[1]}, {min(ok)[0]:.0f} kapi" if ok else "yok"))
PY
python gen/check_ref_play.py data/nets/*_k4_*.json data/nets/*_k8_*.json data/nets/*_k32_*.json 2>&1 | tee -a "$LOG" | grep -E "FARKLI|SONUC"
python gen/check_c.py data/nets/*_k4_*.json data/nets/*_k8_*.json data/nets/*_k32_*.json 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC"
git add -A data results contract gen/out ":!results/k_tarama.pid" ":!results/kuyruk.pid"
git commit -q -m "Termometre cozunurlugu taramasi: K=4/8 (uc gorev), K=32 (LunarLander), secilen tau 5 tohum" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "K TARAMA BITTI" | tee -a "$LOG"
