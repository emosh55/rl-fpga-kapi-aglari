# Boyut taraması: kapı ağı başarımı (19 Kasım 2026)

GPU makinesi (RTX 4090), `train/pilot.py`, 2 katman, K=16, tau = round(sqrt(grup boyutu)), 4 DAgger turu, seçim oyun puanıyla.
Test: 100 tohum (20000–20099), normalize puan = (R − R_rastgele) / (R_usta − R_rastgele). Eşik 0,90.
Her ağın C kodu altın vektörlerle (0 hata) ve Python referansı oyunla (test_R birebir) doğrulandı.

| Görev | Ağ | s0 | s1 | s2 | Ortalama | En düşük |
|---|---|---|---|---|---|---|
| CartPole | 2×32 | 0.854 | 0.708 | 0.675 | 0.745 | 0.675 |
| CartPole | 2×64 | 0.856 | 0.711 | 0.748 | 0.772 | 0.711 |
| CartPole | 2×128 | 0.952 | 0.950 | – | 0.951 | 0.950 |
| CartPole | 2×512 | 0.937 | 0.964 | 0.963 | 0.955 | 0.937 |
| CartPole | 2×1024 | 0.993 | 0.994 | 1.000 | 0.996 | 0.993 |
| Acrobot | 2×64 | 0.968 | 0.978 | 0.965 | 0.971 | 0.965 |
| Acrobot | 2×128 | 0.950 | – | – | 0.950 | 0.950 |
| Acrobot | 2×512 | 0.992 | 0.989 | 0.990 | 0.990 | 0.989 |
| Acrobot | 2×1024 | 0.996 | 0.997 | 0.996 | 0.996 | 0.996 |

## Gözlemler
- CartPole'da 0,90 eşiğini geçen en küçük ağ 2×128; 2×32 ve 2×64 tohuma çok bağlı (0,67–0,86).
- Acrobot daha kolay: 2×64 bile 0,96 üstünde. (Not: rastgele tabanı −499 olduğundan normalize puan cömert.)
- 2×1024 iki görevde de ustaya eşit (≥0,99).
- difflogic ilk katmanın girişlerin en az yarısı olmasını şart koşar: CartPole en az 2×32, Acrobot en az 2×48.
- Eksik: 2×128 için 3. tohum (CartPole s2, Acrobot s1–s2).

H4 için anlamı: başarım eşiğini geçen ağlar 2×128 ve üstü; ARM'in ölçülen kesişimi de 2×128 civarında
(docs/arm_politika_olcum.md). Kart taraması (sw/sweep_timing.c) büyük ağlarda ARM süresini verecek.
