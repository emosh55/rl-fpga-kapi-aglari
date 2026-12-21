#!/usr/bin/env bash
# DAgger katkisinin kontrolu (dis degerlendirme 2026-12-02, oncelik 2): Pendubot 6 Nm, ayni mimari ve tohumlarla
# yalnizca ustanin verisiyle egitilen ogrenci (train/klasik.py --bc_esit: ayni 5 tur x 5000 guncelleme, ayni secim
# kumesiyle en iyi tur, ama tur > 0 yeni durum eklemez). DAgger kosulari zaten var (results/klasik_pendubot_t6_K-*_s*.json);
# onlarin agirlik dosyalarina dokunulmaz (yeni kosularin net_id'si _bc ile biter).
# Aglar: 8 bit 64 (--olcek max; kartta FPGA'da kosan ag) ve float 16; tohum 0-4. Cihaz ozgun kosuyla ayni (JSON'daki
# args.device: 64 b8 islemci, float 16 cuda); tur 0 boylece DAgger kosusuyla ayni olmali (ozet bunu denetler).
#   bash train/dagger_bc.sh      -> arka planda baslar;  izlemek: tail -f results/dagger_bc.out   (~5-10 dk)
# Sonunda: python analysis/dagger_bc.py -> results/dagger_bc_ozet.txt, figs/dagger_bc.png/.svg; commit, push.
set -e
cd "$(dirname "$0")/.."
if [ -z "$DB_ARKA" ]; then
    git pull -q --rebase --autostash
fi
python -c "import gymnasium, sys; sys.path.insert(0, 'train'); import pendubot; gymnasium.make('PendubotT6-v0')" 2>/dev/null || {
    echo "HATA: once 'conda activate fpga-rl' ve 'git pull --rebase --autostash'"; exit 1; }
for f in data/experts/ppo_pendubot_t6_s0.zip data/experts/pendubot_t6_s0_vecnormalize.pkl results/expert_pendubot_t6_s0.json \
         data/states/pendubot_t6_expert_s0.npz analysis/dagger_bc.py; do
    [ -f "$f" ] || { echo "HATA: $f yok"; exit 1; }
done
if [ -z "$DB_ARKA" ]; then
    DB_ARKA=1 nohup bash "$0" > results/dagger_bc.out 2>&1 < /dev/null &
    echo "Basladi (PID $!). Izlemek icin: tail -f results/dagger_bc.out"; exit 0
fi
set -o pipefail
export OMP_NUM_THREADS=2 MKL_NUM_THREADS=2
for h in 64_b8_m 16_b0; do
    for s in 0 1 2 3 4; do
        out=results/klasik_pendubot_t6_K-${h}_bc_s$s.json
        if [ -f "$out" ]; then echo "atla: $out var"; continue; fi
        # ozgun DAgger kosusunun argumanlari (cihaz dahil), uzerine --bc_esit
        ARGS=$(python - "$h" "$s" <<'EOF'
import json, sys
h, s = sys.argv[1], sys.argv[2]
a = json.load(open(f"results/klasik_pendubot_t6_K-{h}_s{s}.json"))["args"]
dev = a["device"]
if dev == "cuda":
    import torch
    dev = "cuda" if torch.cuda.is_available() else "cpu"
x = ["--hidden", a["hidden"], "--bits", str(a["bits"]), "--seed", str(a["seed"]), "--rounds", str(a["rounds"]),
     "--dagger_eps", str(a["dagger_eps"]), "--steps", str(a["steps"]), "--lr", str(a["lr"]), "--batch", str(a["batch"]),
     "--n_sel", str(a["n_sel"]), "--device", dev]
if a.get("in_bits") is not None: x += ["--in_bits", str(a["in_bits"])]
if a.get("in_int") is not None: x += ["--in_int", str(a["in_int"])]
if a.get("olcek") is not None: x += ["--olcek", a["olcek"]]
print(" ".join(x))
EOF
)
        echo "== $h s$s: python train/klasik.py PendubotT6-v0 $ARGS --bc_esit"
        python train/klasik.py PendubotT6-v0 $ARGS --bc_esit 2>&1 | grep -E "^\{'tur'|test_norm|giris:" || true
        [ -f "$out" ] || { echo "HATA: $out olusmadi"; exit 1; }
    done
done
python analysis/dagger_bc.py
git add results/klasik_pendubot_t6_K-*_bc_s*.json data/klasik/pendubot_t6_K-*_bc_s*.json results/dagger_bc_ozet.txt \
        figs/dagger_bc.png figs/dagger_bc.svg results/dagger_bc.out
git commit -q -m "DAgger kontrolu: Pendubot 8 bit 64 ve float 16, esit guncellemeli BC (train/dagger_bc.sh)" || true
for i in 1 2 3 4; do git pull -q --rebase --autostash && git push -q && break; sleep $((i * 5)); done
echo "BITTI: results/dagger_bc_ozet.txt"
