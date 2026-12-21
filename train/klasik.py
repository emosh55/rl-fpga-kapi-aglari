"""H3 (1. adim): klasik ogrenci aglari -- cok katmanli algilayici (MLP) ve dogrusal politika.
Kapi agi pilotuyla (train/pilot.py) ayni ogretmen, ayni veri, ayni BC + DAgger, ayni secim ve test tohumlari.
Nicemleme egitim sirasinda yapilir (QAT, duz gecisli turev). Butun olcekler 2'nin kuvveti, yani her deger
hls4ml'deki ap_fixed / ap_ufixed turlerine birebir denk gelir (sozlesme madde 6):
  giris : (x - mu) / std, ap_fixed<8,3>  (aralik [-4, 4), adim 1/32), ARM'da hesaplanir
  agirlik: katman basina ap_fixed<b, Iw>, Iw en buyuk |w|'den
  sapma : ap_fixed<16,6>
  gizli : ReLU, sonra ap_ufixed<b, Ia>, Ia egitimde gorulen en buyuk degerden (kayan ortalama)
  cikis : tam toplam (genis birikec), argmax, esitlikte en kucuk indeks
Yuvarlama: yarimi yukari (AP_RND), doyurma (AP_SAT). Birikec tam (ap_fixed<32,16>), ara yuvarlama yok.
b = 0: nicemlenmemis float basvuru agi (yalnizca dogruluk karsilastirmasi icin).
--in_bits W: giris turu ap_fixed<W,3> (varsayilan: b > 0 ise 8, b = 0 ise float). Hassasiyet tanisi icin b ile
ayri secilebilir (or. --bits 0 --in_bits 8 = yalnizca giris nicemli); varsayilandan farkliysa net_id'ye _i<W> eklenir.
--in_int I | auto: girisin tamsayi biti (varsayilan 3: aralik [-4, 4) std). 'auto' = ustanin durumlarindaki en buyuk
|(x - mu) / std| degerini kirpmadan alan en kucuk I (yalnizca egitim verisinden; secim/test yok). 3'ten farkliysa
net_id'ye _I<I> eklenir. Neden: Pendubot'ta usta cogunlukla tepede durdugu icin std kucuk, salinim sirasinda giris
4 std'yi asiyor ve ap_fixed<8,3> kirpiyor (docs/pendubot_sonuc.md, giris araligi bolumu).
--olcek std | max: normalizasyon olcegi. std (varsayilan) = ustanin durumlarinin standart sapmasi. max = her boyutta
ustanin durumlarindaki en buyuk |x - mu| / 3.5: tur ap_fixed<8,3> kalir (C ureteci ve hls4ml degismez), her boyut
8 bitin tamamini kullanir, en buyuk deger 3.5'e duser (4'e kadar %14 pay). net_id'ye _m eklenir.
UYARI (12/16 bit): egitim float32'de toplar; 8 bitte bu tam (tamsayi C ile 0 fark, gen/check_klasik_c.py), 12/16 bitte
carpimlar 24 bitlik mantisi asabilir, yani tamsayi aritmetigiyle birebirlik dogrulanmadi. Bu aglar yalnizca 'kac bit
yetiyor' tanisi icindir; donanima tasinacak olursa once tamsayi C ile ayrica dogrulanmali.
--bc_esit: DAgger katkisinin kontrolu. Turlar ayni (tur basina --steps guncelleme, ayni secim kumesiyle en iyi tur
secilir), ama tur > 0 yeni durum eklemez: ogrenci yalnizca ustanin verisiyle, DAgger kosusuyla ayni sayida
guncelleme gorur (davranis klonlama, esit guncelleme). Tur 0 DAgger kosusuyla birebir aynidir. net_id'ye _bc eklenir.
Kullanim: python train/klasik.py CartPole-v1 --hidden 16,16 --bits 8 --seed 0"""
import argparse, copy, json, math, os, subprocess, time
import numpy as np
import torch
from torch import nn
from collect_thresholds import NAMES, load_expert, expert_probs
import gymnasium as gym

SEL_SEEDS = list(range(10000, 10100))   # train/pilot.py ile ayni (model secimi)
TEST_SEEDS = list(range(20000, 20100))  # son test: yalnizca en sonda bir kez

IN_W, IN_I = 8, 3      # giris turu ap_fixed<8,3>
B_W, B_I = 16, 6       # sapma turu ap_fixed<16,6>


def qfix(x, W, I, signed):
    """ap_fixed<W,I> (signed) / ap_ufixed<W,I>, AP_RND + AP_SAT."""
    s = 2.0 ** (W - I)
    lo, hi = (-(2 ** (W - 1)), 2 ** (W - 1) - 1) if signed else (0, 2 ** W - 1)
    return torch.clamp(torch.floor(x * s + 0.5), lo, hi) / s


def ste(x, q):
    return x + (q - x).detach()


def int_bits_signed(m):
    """En kucuk I >= 1, 2^(I-1) >= m."""
    return max(1, math.ceil(math.log2(max(float(m), 1e-12))) + 1)


def int_bits_unsigned(m):
    """En kucuk I >= 0, 2^I >= m."""
    return max(0, math.ceil(math.log2(max(float(m), 1e-12))))


class QLinear(nn.Module):
    def __init__(self, n_in, n_out, bits):
        super().__init__()
        self.lin, self.bits = nn.Linear(n_in, n_out), bits

    def qparams(self):
        w, b = self.lin.weight, self.lin.bias
        if not self.bits:
            return w, b, None
        iw = int_bits_signed(w.detach().abs().max())
        return ste(w, qfix(w, self.bits, iw, True)), ste(b, qfix(b, B_W, B_I, True)), iw

    def forward(self, x):
        w, b, _ = self.qparams()
        return x @ w.t() + b


class QReLU(nn.Module):
    def __init__(self, bits, mom=0.99):
        super().__init__()
        self.bits, self.mom = bits, mom
        self.register_buffer("rmax", torch.zeros(()))

    def ia(self):
        return int_bits_unsigned(self.rmax)

    def forward(self, y):
        r = torch.relu(y)
        if not self.bits:
            return r
        if self.training:   # Ia, yigin en buyuklerinin kayan ortalamasindan; asan degerler doyurulur
            m = r.detach().max()
            self.rmax.copy_(m if float(self.rmax) == 0.0 else self.mom * self.rmax + (1 - self.mom) * m)
        return ste(r, qfix(r, self.bits, self.ia(), False))


class Student(nn.Module):
    def __init__(self, D, hidden, A, bits, mu, std, in_w=None, in_i=IN_I):
        super().__init__()
        self.bits = bits
        self.in_w = (IN_W if bits else 0) if in_w is None else in_w
        self.in_i = in_i
        self.register_buffer("mu", torch.as_tensor(mu, dtype=torch.float32))
        self.register_buffer("std", torch.as_tensor(std, dtype=torch.float32))
        dims = [D] + list(hidden) + [A]
        mods = []
        for i in range(len(dims) - 1):
            mods.append(QLinear(dims[i], dims[i + 1], bits))
            if i < len(dims) - 2:
                mods.append(QReLU(bits))
        self.body = nn.Sequential(*mods)

    def quant_input(self, x):
        xn = (x - self.mu) / self.std
        return qfix(xn, self.in_w, self.in_i, True) if self.in_w else xn

    def forward(self, x):
        return self.body(self.quant_input(x))


def play_batch(task, seeds, policy, record=False):
    """train/pilot.py ile ayni (difflogic gerektirmesin diye kopya). policy: (N, boyut) -> (N,) eylem."""
    envs = [gym.make(task) for _ in seeds]
    obs = [e.reset(seed=s)[0] for e, s in zip(envs, seeds)]
    alive = list(range(len(seeds)))
    R = np.zeros(len(seeds))
    visited = []
    while alive:
        X = np.stack([obs[i] for i in alive]).astype(np.float32)
        if record:
            visited.append(X)
        A = policy(X)
        nxt = []
        for i, a in zip(alive, A):
            obs[i], r, term, trunc, _ = envs[i].step(int(a))
            R[i] += r
            if not (term or trunc):
                nxt.append(i)
        alive = nxt
    return (R, np.concatenate(visited)) if record else R


def act(net, X, device):
    net.eval()
    with torch.no_grad():
        s = net(torch.as_tensor(X, dtype=torch.float32, device=device)).cpu().numpy()
    net.train()
    return np.argmax(s, axis=1)   # esitlikte en kucuk indeks


def train(net, X, P, steps, lr, batch, device, seed):
    g = torch.Generator().manual_seed(seed)
    opt = torch.optim.Adam(net.parameters(), lr=lr)
    x = torch.as_tensor(X, dtype=torch.float32, device=device)
    tgt = torch.as_tensor(P, dtype=torch.float32, device=device)
    net.train()
    for _ in range(steps):
        idx = torch.randint(0, len(x), (batch,), generator=g).to(device)
        loss = -(tgt[idx] * torch.log_softmax(net(x[idx]), dim=1)).sum(1).mean()
        opt.zero_grad()
        loss.backward()
        opt.step()
    return float(loss)


def export(net, path, task, net_id, prov):
    layers, k = [], 0
    mods = list(net.body)
    while k < len(mods):
        q = mods[k]
        w, b, iw = q.qparams()
        relu = k + 1 < len(mods) and isinstance(mods[k + 1], QReLU)
        L = {"n_in": q.lin.in_features, "n_out": q.lin.out_features,
             "W": w.detach().cpu().tolist(), "b": b.detach().cpu().tolist(), "relu": relu}
        if net.bits:
            L.update({"w_type": f"ap_fixed<{net.bits},{iw}>", "b_type": f"ap_fixed<{B_W},{B_I}>"})
            if relu:
                L["a_type"] = f"ap_ufixed<{net.bits},{mods[k + 1].ia()}>"
        layers.append(L)
        k += 2 if relu else 1
    out = {"schema_version": 1, "task": task, "net_id": net_id, "bits": net.bits,
           "input": {"mu": net.mu.cpu().tolist(), "std": net.std.cpu().tolist(),
                     "type": f"ap_fixed<{net.in_w},{net.in_i}>" if net.in_w else "float",
                     "rule": "q = sat(floor((x - mu) / std * 2^(W-I) + 0.5)) / 2^(W-I)"},
           "layers": layers, "rounding": "AP_RND", "saturation": "AP_SAT",
           "accum": "ap_fixed<32,16> (tam)" if net.bits <= 8 and net.in_w <= 8 else "float32 (egitim; tamsayi denkligi dogrulanmadi)",
           "macs": sum(L["n_in"] * L["n_out"] for L in layers), "tie_break": "lowest_index", "provenance": prov}
    with open(path, "w") as f:
        json.dump(out, f)
    return out


def main():
    p = argparse.ArgumentParser()
    p.add_argument("task", choices=list(NAMES))
    p.add_argument("--expert_seed", type=int, default=0)
    p.add_argument("--seed", type=int, default=0)
    p.add_argument("--hidden", default="16", help="gizli katman genislikleri, virgulle; bos = dogrusal politika")
    p.add_argument("--bits", type=int, default=8, choices=[0, 4, 8, 12, 16], help="0 = float basvuru")
    p.add_argument("--in_bits", type=int, default=None, help="giris genisligi (varsayilan: bits > 0 ise 8, degilse float)")
    p.add_argument("--in_int", default=str(IN_I), help="giris tamsayi biti I ya da 'auto' (bkz. ust aciklama)")
    p.add_argument("--olcek", default="std", choices=["std", "max"], help="normalizasyon olcegi (bkz. ust aciklama)")
    p.add_argument("--bc_esit", action="store_true", help="DAgger verisi eklemeden ayni turlar (bkz. ust aciklama)")
    p.add_argument("--rounds", type=int, default=4)
    p.add_argument("--dagger_eps", type=int, default=20)
    p.add_argument("--steps", type=int, default=5000)
    p.add_argument("--lr", type=float, default=0.003)
    p.add_argument("--batch", type=int, default=256)
    p.add_argument("--device", default="cuda")
    p.add_argument("--n_sel", type=int, default=100, help="(yalnizca hizli deneme icin kucultulur)")
    a = p.parse_args()

    torch.manual_seed(a.seed)
    np.random.seed(a.seed)
    torch.backends.cuda.matmul.allow_tf32 = False   # nicemli toplamlar tam kalsin
    name = NAMES[a.task]
    t0 = time.time()
    hidden = [int(h) for h in a.hidden.split(",") if h.strip()]
    D0 = np.load(f"data/states/{name}_expert_s{a.expert_seed}.npz")
    X, P = D0["X"].astype(np.float32), D0["P"].astype(np.float32)
    ref = json.load(open(f"results/expert_{name}_s{a.expert_seed}.json"))
    norm_score = lambda r: (r - ref["R_rastgele"]) / (ref["R_usta"] - ref["R_rastgele"])
    model, vnorm = load_expert(a.task, a.expert_seed)
    mu = X.mean(0)
    std = np.maximum(X.std(0), 1e-3)   # normalizasyon yalnizca ustanin gezdigi durumlardan (secim/test yok)
    if a.olcek == "max":
        std = np.maximum(np.abs(X - mu).max(0) / 3.5, 1e-3).astype(np.float32)
    m = float(np.abs((X - mu) / std).max())
    in_i = int_bits_signed(m) if a.in_int == "auto" else int(a.in_int)
    print(f"giris: ustanin durumlarinda en buyuk |(x - mu) / std| = {m:.2f}, giris tamsayi biti I = {in_i} "
          f"(aralik +-{2 ** (in_i - 1)})", flush=True)
    net = Student(X.shape[1], hidden, P.shape[1], a.bits, mu, std, a.in_bits, in_i).to(a.device)
    ek = f"_i{net.in_w}" if net.in_w != (IN_W if a.bits else 0) else ""
    ek += f"_I{in_i}" if net.in_w and in_i != IN_I else ""
    ek += "_m" if a.olcek == "max" else ""
    ek += "_bc" if a.bc_esit else ""
    net_id = f"K-{'x'.join(map(str, hidden)) or 'lin'}_b{a.bits}{ek}_s{a.seed}"
    sel_seeds, test_seeds = SEL_SEEDS[:a.n_sel], TEST_SEEDS[:a.n_sel]

    hist, best = [], (-np.inf, None, None)
    for rnd in range(a.rounds + 1):  # tur 0 = davranis klonlama
        if rnd > 0 and not a.bc_esit:
            seeds = [1000 + 100 * rnd + i for i in range(a.dagger_eps)]
            _, Xn = play_batch(a.task, seeds, lambda S: act(net, S, a.device), record=True)
            X = np.concatenate([X, Xn.astype(np.float32)])
            P = np.concatenate([P, expert_probs(model, vnorm, Xn).astype(np.float32)])
        loss = train(net, X, P, a.steps, a.lr, a.batch, a.device, a.seed * 1000 + rnd)
        r_sel = play_batch(a.task, sel_seeds, lambda S: act(net, S, a.device)).mean()
        hist.append({"tur": rnd, "veri": len(X), "kayip": round(loss, 4), "secim": float(r_sel),
                     "secim_norm": round(norm_score(r_sel), 4)})
        print(hist[-1], flush=True)
        if r_sel > best[0]:   # secim nicemli agin oyun puanina gore
            best = (r_sel, rnd, copy.deepcopy(net.state_dict()))

    net.load_state_dict(best[2])
    r_test = play_batch(a.task, test_seeds, lambda S: act(net, S, a.device))
    commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip() or "yok"
    os.makedirs("data/klasik", exist_ok=True)
    ex = export(net, f"data/klasik/{name}_{net_id}.json", a.task, net_id,
                {"commit": commit, "seed": a.seed, "secilen_tur": best[1], "args": vars(a)})
    # disa aktarilan agirliklar (nicemli degerler) ayni kararlari vermeli: 2000 durumda kontrol
    chk = X[np.random.default_rng(0).choice(len(X), 2000, replace=False)]
    a_net = act(net, chk, a.device)
    xq = net.quant_input(torch.as_tensor(chk, device=a.device)).cpu().numpy().astype(np.float64)
    h = xq
    for L in ex["layers"]:
        h = h @ np.asarray(L["W"]).T + np.asarray(L["b"])
        if L["relu"]:
            h = np.maximum(h, 0)
            if a.bits:
                I = int(L["a_type"].split(",")[1].rstrip(">")); s = 2.0 ** (a.bits - I)
                h = np.clip(np.floor(h * s + 0.5), 0, 2 ** a.bits - 1) / s
    fark = int((np.argmax(h, 1) != a_net).sum())
    out = {"task": a.task, "net_id": net_id, "commit": commit, "args": vars(a), "bits": a.bits, "hidden": hidden,
           "macs": ex["macs"], "giris_tur": ex["input"]["type"], "giris_en_buyuk_std": round(m, 3),
           "secilen_tur": best[1], "test_R": float(r_test.mean()), "test_R_std": float(r_test.std()),
           "test_norm": round(norm_score(r_test.mean()), 4), "esik_090_gecti": bool(norm_score(r_test.mean()) >= 0.90),
           "secim_norm": round(norm_score(best[0]), 4), "disa_aktarim_farki_2000": fark,
           "katman_turleri": [{k: L[k] for k in ("w_type", "a_type") if k in L} for L in ex["layers"]],
           "turlar": hist, "sure_dk": round((time.time() - t0) / 60, 1)}
    with open(f"results/klasik_{name}_{net_id}.json", "w") as f:
        json.dump(out, f, indent=2)
    with open("results/log.md", "a") as f:
        f.write(f"- {time.strftime('%Y-%m-%d')} klasik {a.task} {net_id}: test norm {out['test_norm']} "
                f"(secim {out['secim_norm']}, MAC {ex['macs']}) ({commit})\n")
    print(json.dumps({k: v for k, v in out.items() if k != "turlar"}, indent=2))
    if fark and a.bits:   # float agda yakin esitlikler float32/float64 farkiyla degisebilir; nicemli agda tam olmali
        raise SystemExit(f"HATA: disa aktarilan agirliklar {fark}/2000 durumda farkli karar veriyor")


if __name__ == "__main__":
    main()
