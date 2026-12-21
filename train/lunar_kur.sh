#!/usr/bin/env bash
# LunarLander-v3 hazirligi (zor gorev): Box2D kurulumu, PPO ustasi (~20-30 dk, CPU), termometre esikleri.
# GPU makinesinde, repo kokunden, env fpga-rl:  bash train/lunar_kur.sh      (h2_kos.sh ile ayni anda calisabilir)
# Terminal kapansa da surmesi icin train/lunar_hepsi.sh ile nohup altinda calistirin.
set -e -o pipefail   # tee ile borudaki hata gizlenmesin
LOG=results/lunar_kur.log
pip install -q "gymnasium[box2d]==1.4.0" 2>&1 | grep -v "^WARNING" || true
python -c "import gymnasium as gym; e = gym.make('LunarLander-v3'); print('LunarLander hazir:', e.observation_space.shape, e.action_space)" | tee -a "$LOG"
python -u train/train_experts.py LunarLander-v3 2>&1 | tee -a "$LOG"
python train/collect_thresholds.py LunarLander-v3 2>&1 | tee -a "$LOG"
echo "LUNAR KURULUM BITTI" | tee -a "$LOG"
