#!/usr/bin/env bash
# LunarLander: usta + esikler (lunar_kur.sh), ardindan boyut x tau taramasi (lunar_tarama.sh), tek seferde.
# Terminal kapansa da surer. GPU makinesinde, repo kokunden, env fpga-rl acikken:
#   bash train/lunar_hepsi.sh            -> arka planda baslatir, ilerlemeyi results/lunar_hepsi.out'a yazar
#   tail -f results/lunar_hepsi.out      -> izlemek icin (Ctrl+C yalnizca izlemeyi durdurur, egitimi degil)
set -e
cd "$(dirname "$0")/.."
python -c "import difflogic, gymnasium" 2>/dev/null || { echo "HATA: once 'conda activate fpga-rl'"; exit 1; }
if pgrep -f "train_experts.py LunarLander|lunar_tarama.sh" > /dev/null; then
    echo "Zaten calisan bir LunarLander isi var:"; pgrep -af "train_experts.py LunarLander|lunar_tarama.sh"; exit 1
fi
OUT=results/lunar_hepsi.out
nohup bash -c '
  if [ ! -f results/expert_lunarlander_s0.json ]; then bash train/lunar_kur.sh || { echo "HATA: lunar_kur durdu"; exit 1; }; fi
  bash train/lunar_tarama.sh
' > "$OUT" 2>&1 < /dev/null &
echo "Basladi (PID $!). Izlemek icin: tail -f $OUT"
