#!/usr/bin/env bash
# GPU makinesi kuyrugu (sirayla, tek komut; terminal kapansa da surer):
#   bash train/kuyruk.sh   -> arka planda baslar;  izlemek: tail -f results/kuyruk.out
# 1. tau=1 kenar denemesi (K=16): CartPole 2x128, Acrobot 2x64 ve 2x128 (tau 2 izgaranin kenariydi). Tohum 0-2;
#    train/tau_sec.py (yalnizca secim kumesi) tau=1'i secerse tohum 3-4 de.
# 1b. DAgger ogrenme orani: CartPole 2x32 t3 ve 2x128 t2, lr 0.001, tohum 0-2; tur basina secim puani lr 0.01 ile.
# 2. LunarLander 3x128 t6 ve 2x192 t8 (5 tohumun 4'unde gecti): ogrenme orani 0.005 / 0.02 ve 4 kat adim (20000),
#    tohum 0-4. Cesit, 5 tohumun SECIM kumesi ortalamasiyla secilir; test yalnizca raporlanir.
#    Soru: yeten en kucuk LunarLander agi ~370 kapi mi (ARM onde) yoksa 504 mu (FPGA onde)?
# 3. Termometre cozunurlugu taramasi (train/k_tarama.sh; K=4/8 uc gorev, K=32 LunarLander).
# 4. H1 guven araliklari yeniden uretilir: docs/h1_guven.md (analysis/h1_guven.py).
# Her adim kendi sonucunu commit eder ve push'lar. Toplam yaklasik 2.5-3 saat.
set -e
cd "$(dirname "$0")/.."
if [ -z "$KUYRUK_ARKA" ]; then
    python -c "import difflogic, gymnasium; gymnasium.make('LunarLander-v3')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
    for n in cartpole acrobot lunarlander; do
        [ -f "data/states/${n}_expert_s0.npz" ] && [ -f "results/expert_${n}_s0.json" ] || {
            echo "HATA: $n icin usta durumlari yok (data/states/${n}_expert_s0.npz)"; exit 1; }
    done
    for p in kuyruk k_tarama; do
        if [ -f "results/$p.pid" ] && kill -0 "$(cat "results/$p.pid")" 2>/dev/null; then
            echo "HATA: $p hala calisiyor (PID $(cat "results/$p.pid"))"; exit 1; fi
    done
    if pgrep -f "train/pilot.py|train/klasik.py" > /dev/null; then
        echo "HATA: hala calisan bir egitim var, bitmesini bekleyin:"; pgrep -af "train/pilot.py|train/klasik.py"; exit 1
    fi
    git pull -q --rebase --autostash
    python train/esik_k.py 4 8 32 || exit 1
    KUYRUK_ARKA=1 nohup bash "$0" > results/kuyruk.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/kuyruk.out"; exit 0
fi
set -o pipefail
echo $$ > results/kuyruk.pid; trap 'rm -f results/kuyruk.pid' EXIT
LOG=results/kuyruk.log
TMP=$(mktemp)
run() {  # run <Gorev-v1> <pilot.py argumanlari...>
    echo "=== $* ===" | tee -a "$LOG"
    if ! python train/pilot.py "$@" < /dev/null > "$TMP" 2>&1; then
        cat "$TMP" >> "$LOG"; tail -20 "$TMP"; echo "HATA: egitim durdu"; exit 1
    fi
    cat "$TMP" >> "$LOG"
    grep -E '"(net_id|test_norm|sure_dk)"' "$TMP" || true
}
kaydet() {
    git add -A data results contract gen/out docs ":!results/kuyruk.pid" ":!results/k_tarama.pid"
    git commit -q -m "$1" || true
    git pull --rebase --autostash -q && git push -q && git log --oneline -1
}
dogrula() {  # ref oyunu ve C, verilen ag dosyalari icin; kalirsa kuyruk durmaz, uyari yazar (sonra bakilir)
    python gen/check_ref_play.py "$@" 2>&1 | tee -a "$LOG" | grep -E "FARKLI|SONUC" ||
        echo "UYARI: ref oyunu dogrulamasi KALDI ($1 ...)" | tee -a "$LOG"
    python gen/check_c.py "$@" 2>&1 | tee -a "$LOG" | grep -E "[1-9][0-9]* hata|SONUC" ||
        echo "UYARI: C dogrulamasi KALDI ($1 ...)" | tee -a "$LOG"
}

# ---------- 1. tau=1 ----------
echo "### 1. tau=1 kenar denemesi" | tee -a "$LOG"
for c in "CartPole-v1 cartpole 128" "Acrobot-v1 acrobot 64" "Acrobot-v1 acrobot 128"; do read -r T n w <<< "$c"
    for s in 0 1 2; do
        [ -f "results/pilot_${n}_G-2x${w}_k16_tau1_s$s.json" ] || run "$T" --width "$w" --tau 1 --seed "$s"
    done
done
python train/tau_sec.py --liste > "$TMP.sec"
while read -r T n w t; do
    case "$n $w" in "cartpole 128"|"acrobot 64"|"acrobot 128")
        echo "secilen tau: $n 2x$w -> $t" | tee -a "$LOG"
        if [ "$t" = "1" ]; then
            for s in 3 4; do [ -f "results/pilot_${n}_G-2x${w}_k16_tau1_s$s.json" ] || run "$T" --width "$w" --tau 1 --seed "$s"; done
        fi;;
    esac
done < "$TMP.sec"
python train/tau_sec.py | grep -E "gorev|CartPole  2x128 |Acrobot   2x64 |Acrobot   2x128 " | tee -a "$LOG"
dogrula data/nets/cartpole_G-2x128_k16_tau1_s*.json data/nets/acrobot_G-2x64_k16_tau1_s*.json \
        data/nets/acrobot_G-2x128_k16_tau1_s*.json
kaydet "tau=1 kenar denemesi: CartPole 2x128, Acrobot 2x64 ve 2x128 (secim kumesiyle)"

# ---------- 1b. DAgger ogrenme orani: CartPole 2x32 t3 ve 2x128 t2, lr 0.001, tohum 0-2 ----------
# DAgger turlari ayni ayarla CartPole'u dusuruyor, LunarLander'i yukseltiyor; yuksek lr tek basina neden mi?
echo "### 1b. DAgger ogrenme orani denemesi (CartPole, lr 0.001)" | tee -a "$LOG"
for c in "32 3" "128 2"; do read -r w t <<< "$c"
    for s in 0 1 2; do
        [ -f "results/pilot_cartpole_G-2x${w}_k16_tau${t}_s${s}_lr0.001.json" ] ||
            run CartPole-v1 --width "$w" --tau "$t" --seed "$s" --lr 0.001
    done
done
python - <<'PY' | tee -a "$LOG" | tee results/dagger_lr_cartpole.txt
import json, numpy as np
print("CartPole DAgger: secim kumesi normu, tur basina tohum 0-2 ortalamasi (tur 0 = davranis klonlama)")
print("ag      tau  lr      tur0    tur1    tur2    tur3    tur4    DAgger-BC(son)  en iyi-BC  secilen turlar  test ort")
for w, t in [(32, 3), (128, 2)]:
    for suf, lr in [("", "0.01"), ("_lr0.001", "0.001")]:
        d = [json.load(open(f"results/pilot_cartpole_G-2x{w}_k16_tau{t}_s{s}{suf}.json")) for s in range(3)]
        T = np.array([[x["secim_ayrik_norm"] for x in di["turlar"]] for di in d])
        m = T.mean(0)
        print(f"2x{w:<5} t{t:<3} {lr:<6} " + "  ".join(f"{v:.3f}" for v in m) +
              f"   {np.mean(T[:, -1] - T[:, 0]):+.3f}          {np.mean(T[:, 1:].max(1) - T[:, 0]):+.3f}     "
              f"{[di['secilen_tur'] for di in d]}       {np.mean([di['test_norm'] for di in d]):.4f}")
PY
dogrula data/nets/cartpole_G-2x32_k16_tau3_s*_lr0.001.json data/nets/cartpole_G-2x128_k16_tau2_s*_lr0.001.json
kaydet "DAgger ogrenme orani denemesi: CartPole 2x32/2x128 lr 0.001, tur basina secim puani"

# ---------- 2. LunarLander 3x128 / 2x192: ogrenme orani ve adim ----------
echo "### 2. LunarLander 3x128 t6 ve 2x192 t8: ogrenme orani ve adim cesitleri" | tee -a "$LOG"
for c in "3 128 6" "2 192 8"; do read -r L w t <<< "$c"
    for v in "--lr 0.005|_lr0.005" "--lr 0.02|_lr0.02" "--steps 20000|_st20000"; do
        arg=${v%|*}; suf=${v#*|}
        for s in 0 1 2 3 4; do
            [ -f "results/pilot_lunarlander_G-${L}x${w}_k16_tau${t}_s${s}${suf}.json" ] ||
                run LunarLander-v3 --layers "$L" --width "$w" --tau "$t" --seed "$s" $arg
        done
    done
done
python - <<'PY' | tee -a "$LOG"
import json, sys, numpy as np
sys.path.insert(0, "gen"); import ref, gen_c
satir, secim = [], []
for L, w, t in [(3, 128, 6), (2, 192, 8), (2, 256, 8)]:
    sonuc = {}
    for suf in ["", "_lr0.005", "_lr0.02", "_st20000"]:
        v = []
        for s in range(5):
            try:
                d = json.load(open(f"results/pilot_lunarlander_G-{L}x{w}_k16_tau{t}_s{s}{suf}.json"))
            except FileNotFoundError:
                continue
            net = ref.load_net(f"data/nets/lunarlander_{d['net_id']}.json")
            v.append((max(x["secim_ayrik_norm"] for x in d["turlar"]), d["test_norm"],
                      sum(len(x) for x in gen_c.used_sets(net)[1:])))
        if len(v) == 5:
            sonuc[suf] = v
    en_iyi = max(sonuc, key=lambda k: np.mean([x[0] for x in sonuc[k]]))
    if (L, w) != (2, 256):
        secim.append(f"{L} {w} {t} {en_iyi or '-'}")
    for suf, v in sonuc.items():
        te = [x[1] for x in v]
        satir.append(f"{L}x{w:<4} t{t:<3} {suf.lstrip('_') or 'varsayilan':<11} {np.mean([x[0] for x in v]):.4f}      "
                     f"{np.mean(te):.4f}   {min(te):.4f}  {sum(x >= .9 for x in te)}/5   {np.mean([x[2] for x in v]):5.0f}"
                     f"{'  <== secildi' if suf == en_iyi else ''}")
print("ag      tau  cesit       secim(5)    test ort  min     gecen  kapi")
print("\n".join(satir))
open("results/cesit_secimi_lunar.txt", "w").write("\n".join(secim) + "\n")
PY
dogrula data/nets/lunarlander_G-3x128_k16_tau6_s*_*.json data/nets/lunarlander_G-2x192_k16_tau8_s*_*.json
kaydet "LunarLander 3x128 t6 / 2x192 t8: ogrenme orani 0.005/0.02 ve 20000 adim, 5 tohum, cesit secim kumesiyle"

# ---------- 3. K taramasi ----------
echo "### 3. Termometre cozunurlugu (K) taramasi" | tee -a "$LOG"
K_TARAMA_ARKA=1 bash train/k_tarama.sh || echo "UYARI: K taramasi hata verdi; results/k_tarama.log'a bakin" | tee -a "$LOG"

# ---------- 4. H1 guven araliklari ----------
echo "### 4. H1 guven araliklari" | tee -a "$LOG"
python analysis/h1_guven.py > docs/h1_guven.md
kaydet "H1 guven araliklari (bootstrap) yeni sonuclarla guncellendi"
echo "KUYRUK BITTI" | tee -a "$LOG"
