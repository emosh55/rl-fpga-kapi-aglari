"""Python referansini difflogic'ten bagimsiz bir capaya baglar: ag JSON'u ile oyunu oynatir, test tohumlarinda
(20000-20099, pilot.py ile ayni) ortalama odulu results/pilot_*.json'daki degerle karsilastirir.
GPU makinesinde calisir (gymnasium gerekir). Kullanim: python gen/check_ref_play.py [data/nets/*.json]"""
import glob, json, os, sys
import numpy as np
import gymnasium as gym
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref

TEST_SEEDS = list(range(20000, 20100))


def play(net, seeds):
    R = []
    for s in seeds:
        env = gym.make(net["task"])
        obs, _ = env.reset(seed=s)
        tot, done = 0.0, False
        while not done:
            a = int(ref.act(net, obs[None])[0])
            obs, r, term, trunc, _ = env.step(a)
            tot += r
            done = term or trunc
        R.append(tot)
    return float(np.mean(R))


def main():
    nets = sys.argv[1:] or sorted(glob.glob("data/nets/*.json"))
    fails = 0
    for path in nets:
        net = ref.load_net(path)
        R = play(net, TEST_SEEDS)
        pj = f"results/pilot_{ref.NAMES[net['task']]}_{net['net_id']}.json"
        if os.path.exists(pj):
            want = json.load(open(pj))["test_R"]
            ok = abs(R - want) < 0.01
            fails += not ok
            print(f"{ref.NAMES[net['task']]} {net['net_id']}: ref {R:.2f}, pilot test_R {want:.2f} -> "
                  f"{'ESLESTI' if ok else 'FARKLI'}")
        else:
            print(f"{ref.NAMES[net['task']]} {net['net_id']}: ref {R:.2f} (pilot dosyasi yok)")
    print(f"SONUC: {len(nets)} ag, " + ("GECTI" if fails == 0 else f"{fails} FARKLI"))
    sys.exit(fails != 0)


if __name__ == "__main__":
    main()
