"""Swing-up on denemesi 1: PPO uzmani (SB3 MlpPolicy, VecNormalize, 16 ortam, 2M adim, tohum 0, CPU).
Kullanim: python train/swingup_ppo.py 2000000 CIKTI_KLASORU  -> ppo_swing.zip, ppo_swing_vn.pkl; test tohumlari 20000-20099."""
import os, sys, time, json, numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import swingup, gymnasium as gym
from stable_baselines3 import PPO
from stable_baselines3.common.env_util import make_vec_env
from stable_baselines3.common.vec_env import VecNormalize
from stable_baselines3.common.callbacks import BaseCallback
N = int(sys.argv[1]) if len(sys.argv) > 1 else 2_000_000
class P(BaseCallback):
    def __init__(s): super().__init__(); s.n = 100_000; s.t0 = time.time()
    def _on_step(s):
        if s.num_timesteps >= s.n:
            s.n += 100_000; ep = [e["r"] for e in s.model.ep_info_buffer]
            print(f"adim {s.num_timesteps} ort_odul {np.mean(ep) if ep else -1:.1f} {(time.time()-s.t0)/60:.1f} dk", flush=True)
        return True
env = VecNormalize(make_vec_env("CartPoleSwingUp-v0", n_envs=16, seed=0), norm_reward=True)
m = PPO("MlpPolicy", env, n_steps=256, batch_size=256, gae_lambda=0.95, gamma=0.99, n_epochs=10, ent_coef=0.0,
        learning_rate=3e-4, seed=0, device="cpu", verbose=0)
m.learn(N, callback=P())
env.training = False; env.norm_reward = False
m.save(sys.argv[2] + "/ppo_swing"); env.save(sys.argv[2] + "/ppo_swing_vn.pkl")
e = gym.make("CartPoleSwingUp-v0")
R = []
for s in range(20000, 20100):
    o, _ = e.reset(seed=s); tot = 0; done = False
    while not done:
        a, _ = m.predict(env.normalize_obs(o), deterministic=True); o, r, te, tr, _ = e.step(int(a)); tot += r; done = te or tr
    R.append(tot)
print("TEST R_usta", np.mean(R), np.std(R), "min", np.min(R), flush=True)
