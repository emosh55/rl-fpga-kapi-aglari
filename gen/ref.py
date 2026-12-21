"""Python referansi (sozlesme v1). Yalnizca data/nets/<gorev>_<net_id>.json okur; torch/difflogic gerekmez.
C ve VHDL ureticilerinin cikisi bununla karsilastirilir."""
import json
import numpy as np

NAMES = {"CartPole-v1": "cartpole", "Acrobot-v1": "acrobot", "LunarLander-v3": "lunarlander",
         "CartPoleSwingUp-v0": "swingup", "Pendubot-v0": "pendubot", "PendubotT6-v0": "pendubot_t6"}


def load_net(path):
    with open(path) as f:
        net = json.load(f)
    assert net["schema_version"] == 1, "sozlesme v1 bekleniyor"
    net["_T"] = np.asarray(net["encoding"]["thresholds"], dtype=np.float32)       # (D, K)
    net["_L"] = [np.asarray(l["gates"], dtype=np.int64) for l in net["layers"]]  # her biri (genislik, 3)
    return net


def n_bits(net):
    e = net["encoding"]
    return e["obs_dim"] * e["thresholds_per_dim"]


def n_words(net):
    return (n_bits(net) + 31) // 32


def encode_bits(net, X):
    """Gozlemler (N, D) -> bitler (N, D*K) uint8. Madde 1-2: float32, x > t, i = d*K + j."""
    X = np.asarray(X, dtype=np.float32)
    return (X[:, :, None] > net["_T"][None]).reshape(len(X), -1).astype(np.uint8)


def bits_to_words(bits):
    N, B = bits.shape
    W = (B + 31) // 32
    w = np.zeros((N, W), dtype=np.uint64)
    for i in range(B):
        w[:, i // 32] |= bits[:, i].astype(np.uint64) << np.uint64(i % 32)
    return w.astype(np.uint32)


def words_to_bits(net, words):
    words = np.asarray(words, dtype=np.uint32)
    B = n_bits(net)
    i = np.arange(B)
    return ((words[:, i // 32] >> (i % 32).astype(np.uint32)) & 1).astype(np.uint8)


def forward_bits(net, bits):
    """Kapi katmanlari. Madde 4: cikis = (tur >> (3 - (2A + B))) & 1, A = indices[0], B = indices[1]."""
    x = bits.astype(np.int64)
    for g in net["_L"]:
        t, a, b = g[:, 0], g[:, 1], g[:, 2]
        A, B = x[:, a], x[:, b]
        x = (t[None] >> (3 - (2 * A + B))) & 1
    return x.astype(np.uint8)


def scores_from_out(net, out):
    """Madde 5: ardisik esit gruplardaki 1'lerin sayisi."""
    k = net["output"]["num_actions"]
    gs = net["output"]["group_size"]
    assert out.shape[1] == k * gs
    return out.reshape(len(out), k, gs).sum(-1).astype(np.int64)


def action_from_scores(scores):
    return np.argmax(scores, axis=1)  # esitlikte en kucuk indeks (numpy argmax ilkini verir)


def eval_words(net, words):
    """Giris kelimeleri (N, W) -> (puanlar (N, k), eylemler (N,))."""
    s = scores_from_out(net, forward_bits(net, words_to_bits(net, words)))
    return s, action_from_scores(s)


def act(net, X):
    """Gozlemler -> eylemler (oyun oynatmak icin)."""
    s = scores_from_out(net, forward_bits(net, encode_bits(net, X)))
    return action_from_scores(s)
