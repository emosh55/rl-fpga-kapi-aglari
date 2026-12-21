"""Sozlesme madde 4: kapi numarasi -> dogruluk tablosu. Kural: cikis = (id >> (3 - (2*A + B))) & 1.
difflogic'in kendi katmaniyla (secilen implementation) 16 kapinin hepsi denenir."""
import sys
import torch
from difflogic import LogicLayer

device = sys.argv[1] if len(sys.argv) > 1 else "cuda"
impl = "cuda" if device == "cuda" else "python"
layer = LogicLayer(2, 16, device=device, implementation=impl)
layer.indices = (torch.zeros(16, dtype=torch.int64, device=device),   # her kapinin A girisi = bit 0
                 torch.ones(16, dtype=torch.int64, device=device))    # her kapinin B girisi = bit 1
with torch.no_grad():
    layer.weights.copy_(torch.eye(16, device=device) * 10)            # kapi i -> tur i (one-hot)
layer.eval()
x = torch.tensor([[0., 0.], [0., 1.], [1., 0.], [1., 1.]], device=device)  # satirlar: AB = 00, 01, 10, 11
y = layer(x).round().int().cpu()                                    # (4 girdi, 16 kapi)
bad = 0
for g in range(16):
    for r, (A, B) in enumerate([(0, 0), (0, 1), (1, 0), (1, 1)]):
        want = (g >> (3 - (2 * A + B))) & 1
        bad += int(y[r, g]) != want
print("".join(f"{g:>3}" for g in range(16)))
for r in range(4):
    print("".join(f"{int(v):>3}" for v in y[r]), " AB =", ["00", "01", "10", "11"][r])
print("Kapi tablosu dogru" if bad == 0 else f"HATA: {bad} hucre uyusmuyor")
sys.exit(1 if bad else 0)
