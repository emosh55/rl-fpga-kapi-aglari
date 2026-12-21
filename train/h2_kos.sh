#!/usr/bin/env bash
# Buyuk aglarda tau taramasi + H2 dayaniklilik (usta dahil) + repoya gonderme. GPU makinesinde, repo kokunden, env fpga-rl:
#   git pull -q && bash train/h2_kos.sh          (yaklasik 25-35 dk)
set -e
bash train/tau_tarama.sh
python train/h2_dayaniklilik.py --usta 2>&1 | tee results/h2_dayaniklilik.log | grep -v "bitti ("
git add -A data results contract gen/out
git commit -q -m "Buyuk aglarda tau taramasi ve H2 dayaniklilik (usta dahil)"
git pull --rebase --autostash -q && git push -q && git log --oneline -1
echo "H2 KOSUSU BITTI"
