# H4 kesişim taraması: ARM'de kapı ağı süresi ağ boyutuna göre (20 Kasım 2026)

Program `sw/sweep_timing.c`, platform `arty_ps` (bitstream yok), gcc 12.2 `-O2`, Cortex-A9 650 MHz.
23 ağ: 9 eğitilmiş (`data/nets`) + 14 rastgele kapılı (`data/nets_random`). Ham sonuç: `results/sweep_2026-11-20.csv`.
Doğruluk: kartta 23 ağ × 64 altın vektör, 0 hata. Süre: yalnız ağ (`policy()`, termometre hariç), 100'lük grup medyanı / 100.
Ağlar fonksiyon işaretçisiyle çağrıldı; eğitilmiş 2×128 sonuçları dünkü doğrudan ölçümle aynı (642.1 / 643.7, 539.5 / 535.9 ns).

## Eğitilmiş ağlar

| Ağ | CartPole ARM (ns) | FPGA iletişim | Kazanan | Acrobot ARM (ns) | FPGA iletişim | Kazanan |
|---|---|---|---|---|---|---|
| 2×32 | 156.8 | 623.1 | ARM 4.0× | – | | |
| 2×64 | 282.9 | 623.1 | ARM 2.2× | 256.0 | 835.4 | ARM 3.3× |
| 2×128 | 642.1 | 623.1 | ≈ eşit | 539.5 | 835.4 | ARM 1.5× |
| 2×512 | 2732.2 | 623.1 | FPGA 4.4× | 2942.9 | 835.4 | FPGA 3.5× |
| 2×1024 | 5490.5 | 623.1 | FPGA 8.8× | 5827.8 | 835.4 | FPGA 7.0× |

## Doğrusal model (23 ağ)
ARM süresi kullanılan kapı sayısıyla doğrusal: CartPole ≈ 2.68 ns/kapı, Acrobot ≈ 2.85 ns/kapı (≈ 1.8 çevrim/kapı), sabit terim ≈ 0.
Kesişim (ARM = FPGA iletişimi): **CartPole ≈ 230 kapı** (2×128 civarı), **Acrobot ≈ 300 kapı** (2×128 ile 2×256 arası).
Rastgele ağlar eğitilmişlerle aynı eğride: süre ağırlıklara değil kapı sayısına bağlı.

## Başarımla birlikte (docs/boyut_taramasi.md)
- CartPole'da 0.90 eşiğini güvenle geçen en küçük ağ 2×128 → tam kesişimde. Daha iyi ağlar (2×1024, norm 0.996) FPGA'da 8.8× hızlı.
- Acrobot'ta 2×64 bile 0.97 → en küçük iyi ağ ARM'de 3.3× hızlı. 2×512 / 2×1024 (0.99+) FPGA'da 3.5–7×.
- Sonuç: "küçük yeterli ağ" için ARM, "en iyi ağ" için FPGA. Kesişim görevin giriş genişliğine (W) bağlı.

## Hızlı termometre (olumsuz sonuç)
`sw/thermo_fast.h` (tamsayı anahtar) bitleri birebir verdi (0 fark) ama hızlanmadı: CartPole 844.5 → 871.3 ns, Acrobot 1228.1 → 1275.9 ns.
Darboğaz karşılaştırma değil; döngü ve bit yerleştirme. Termometre iki yolda da aynı olduğundan kesişimi değiştirmez.

## Çekinceler
- FPGA tarafı loopback iletişimi + ~10 ns hesap varsayımı. 2×1024'te 512 bitlik toplama ağacı 100 MHz'te birkaç çevrim sürebilir (+10–40 ns); gerçek değer gate-net IP'si kartta ölçülünce (M2).
- 2×1024 ağın XC7Z010'a sığması sentezle doğrulanmalı (hw/sentez_oot.tcl).
