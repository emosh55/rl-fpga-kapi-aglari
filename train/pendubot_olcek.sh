#!/usr/bin/env bash
# Pendubot: 8 bit ogrencilerde giris olcegi duzeltmesi (docs/pendubot_sonuc.md, "Giris araligi" bolumu).
# Terminal kapansa da surer:
#   bash train/pendubot_olcek.sh      -> arka planda baslar;  izlemek: tail -f results/pendubot_olcek.out
# Bulgu (pendubot_hassasiyet, 52968d6): 8 bit kaybi bit sayisindan degil giris kirpmasindan. Giris (x - mu) / std,
#   ap_fixed<8,3> = [-4, 4) std; usta cogunlukla tepede durdugu icin std kucuk, salinimda giris 4 std'yi asiyor
#   (10 Nm'de sin q1 en cok 8.9 std). 12/16 bit de ayni [-4, 4) araliginda oldugu icin yardim etmedi.
#   Float ogrenciye yalnizca kirpma eklenince 0.99 -> 0.02-0.53; yalnizca 1/32 yuvarlama eklenince 0.99'da kaliyor.
# Duzeltme: --olcek max (train/klasik.py): her boyutta std = ustanin durumlarindaki en buyuk |x - mu| / 3.5.
#   Tur ap_fixed<8,3> kalir, C ureteci (gen/gen_klasik_c.py) ve hls4ml donusturucu degismez.
# Ogrenciler (iki tork, 5 tohum, hepsi --olcek max): dogrusal, 16, 32, 64, 16x16, 32x32, 64x64 (8 bit),
#   32x32 4 bit agirlik, tani: 16 yalnizca giris 8 bit (agirlik float), 16 yalnizca agirlik 8 bit (giris float).
# Sonra yarisma ayarlariyla oynatma (train/pendubot_yarisma.py), ozet results/pendubot_olcek_ozet.txt, commit, push.
# Ogrenciler ISLEMCIDE ve paralel (KDEV=cpu, ayni anda PAR = nproc/2, en cok 12). Kesilirse ayni komut: biten atlanir.
# On tahmin: docs/pendubot_olcek_tahmin.md (kosudan once yazildi).
set -e
cd "$(dirname "$0")/.."
BEKLE="train/pilot.py|train/klasik.py|train/train_experts.py|train/termo_mlp.py|train/swingup_.*\.sh|train/pendubot_(deneme|hassasiyet)"
if [ -z "$PO_ARKA" ]; then
    git pull -q --rebase --autostash
    python -c "import gymnasium, stable_baselines3, sys; sys.path.insert(0, 'train'); import pendubot; gymnasium.make('PendubotT6-v0')" 2>/dev/null || {
        echo "HATA: once 'conda activate fpga-rl' ve 'git pull --rebase --autostash'"; exit 1; }
    grep -q -- '--olcek' train/klasik.py || { echo "HATA: train/klasik.py eski (git pull calismadi mi?)"; exit 1; }
    for f in results/expert_pendubot_s0.json results/expert_pendubot_t6_s0.json data/states/pendubot_expert_s0.npz data/states/pendubot_t6_expert_s0.npz; do
        [ -f "$f" ] || { echo "HATA: $f yok (once pendubot_deneme.sh ve pendubot_hassasiyet.sh)"; exit 1; }
    done
    if pgrep -f "$BEKLE" > /dev/null; then
        echo "Not: calisan bir egitim var; bu kosu o bitince kendiliginden baslayacak."
    fi
    PO_ARKA=1 nohup bash "$0" > results/pendubot_olcek.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/pendubot_olcek.out"; exit 0
fi
set -o pipefail
while pgrep -f "$BEKLE" > /dev/null; do
    echo "baska egitim suruyor, bekleniyor $(date '+%T')"; sleep 120
done
LOG=results/pendubot_olcek.log
KILIT=$(mktemp)
KDEV=${KDEV:-cpu}
PAR=${PAR:-$(( $(nproc) / 2 ))}; [ "$PAR" -gt 12 ] && PAR=12; [ "$PAR" -lt 1 ] && PAR=1
echo "PENDUBOT OLCEK basladi $(date '+%F %T'); ogrenciler $KDEV, ayni anda $PAR egitim" | tee -a "$LOG"

kid() {  # kid <gorev adi> <gizli> <bit> <giris bit> <tohum>  -> sonuc dosyasi (train/klasik.py net_id kurali, _m ile)
    local h=$2; [ -z "$h" ] && h=lin; local ek=""
    if [ "$3" = 0 ]; then [ "$4" != 0 ] && ek="_i$4"; else [ "$4" != 8 ] && ek="_i$4"; fi
    echo "results/klasik_$1_K-${h//,/x}_b$3${ek}_m_s$5.json"
}
kad() { case $1 in Pendubot-v0) echo pendubot;; PendubotT6-v0) echo pendubot_t6;; *) echo "HATA: bilinmeyen gorev $1" >&2; return 1;; esac; }
kjob() {  # kjob <gorev> <gizli|lin> <bit> <giris bit> <tohum>
    local g=$1 h=$2 b=$3 i=$4 s=$5 ad t; [ "$h" = lin ] && h=""
    ad=$(kad "$g") || return 1
    [ -f "$(kid "$ad" "$h" "$b" "$i" "$s")" ] && return 0
    t=$(mktemp)
    local ok=0
    OMP_NUM_THREADS=1 python train/klasik.py "$g" --hidden "$h" --bits "$b" --in_bits "$i" --olcek max --seed "$s" \
        --device "$KDEV" < /dev/null > "$t" 2>&1 || ok=1
    { flock 9; { echo "=== $g klasik gizli '$h' bit $b giris $i olcek max tohum $s ==="; cat "$t"; } >> "$LOG"; } 9> "$KILIT"
    if [ $ok = 0 ]; then
        echo "$g '${h:-lin}' b$b i$i s$s: $(grep -oE '"test_norm": [-0-9.]+' "$t"), $(grep -oE '"sure_dk": [0-9.]+' "$t")"
    else
        echo "HATA: $g '${h:-lin}' b$b i$i s$s egitimi durdu"; tail -20 "$t"
    fi
    rm -f "$t"; return $ok
}
export -f kjob kid kad; export LOG KDEV KILIT

for s in 0 1 2 3 4; do
    for g in PendubotT6-v0 Pendubot-v0; do
        for c in "lin 8 8" "16 8 8" "32 8 8" "64 8 8" "16,16 8 8" "32,32 8 8" "64,64 8 8" "32,32 4 8" "16 0 8" "16 8 0"; do
            echo "$g $c $s"
        done
    done
done | xargs -P "$PAR" -L 1 bash -c 'kjob "$@"' _ || { echo "HATA: bir ogrenci egitimi durdu (yukarida)"; exit 1; }
echo "OGRENCILER BITTI $(date '+%T')" | tee -a "$LOG"

echo "=== yarisma simulatoru ayarlariyla oynatma ===" | tee -a "$LOG"
python train/pendubot_yarisma.py Pendubot-v0 PendubotT6-v0 2>&1 | tee -a "$LOG" | tail -3

python - <<'PY' | tee -a "$LOG" | tee results/pendubot_olcek_ozet.txt
import glob, json, re, collections, numpy as np
def tablo(name, baslik):
    k = collections.defaultdict(list)
    for f in glob.glob(f"results/klasik_{name}_K-*.json"):
        d = json.load(open(f))
        m = re.fullmatch(r"K-(.+?)_b(\d+)(?:_i(\d+))?(?:_I(\d+))?(_m)?_s(\d)", d["net_id"])
        if not m or m[4]:
            continue
        b = int(m[2]); i = int(m[3]) if m[3] else (8 if b else 0)
        k[(m[1], b, i, "max" if m[5] else "std")].append((d["test_norm"], d["macs"]))
    print(f"\n{baslik}")
    print("ag        agirlik  giris  olcek  MAC   tohum  test ort   min    0.90'i gecen")
    for (h, b, i, o), v in sorted(k.items(), key=lambda x: (x[0][0] != "lin", len(x[0][0]), x[0][0], x[0][1] or 99, x[0][2] or 99, x[0][3])):
        te = [x[0] for x in v]
        print(f"{h:<9} {b if b else 'float':<8} {i if i else 'float':<6} {o:<6} {v[0][1]:<6}{len(v)}      {np.mean(te):.4f}   "
              f"{min(te):.4f}  {sum(x >= .9 for x in te)}/{len(te)}")
print("Pendubot giris olcegi duzeltmesi (train/pendubot_olcek.sh); olcek std = eski kurulum, max = yeni")
tablo("pendubot_t6", "PendubotT6-v0 (6 Nm, yarisma tork siniri):")
tablo("pendubot", "Pendubot-v0 (10 Nm):")
print("\nYarisma ayarlariyla oynatma: results/pendubot_yarisma.txt")
PY
git add -A results/pendubot_olcek* results/pendubot_yarisma.txt results/klasik_pendubot* results/log.md data/klasik/pendubot* 2>/dev/null || true
git commit -q -m "Pendubot giris olcegi duzeltmesi (--olcek max): iki tork, 5 tohum; results/pendubot_olcek_ozet.txt" || true
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "PENDUBOT OLCEK BITTI $(date '+%F %T')" | tee -a "$LOG"
