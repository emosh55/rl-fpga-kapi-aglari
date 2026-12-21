# Karşılaştırma: gözlemden eyleme karar süresi, kartta ölçülen

Otomatik: `python analysis/karsilastirma.py`. Tüm süreler Arty Z7-10 üzerinde ölçüldü (ARM 650 MHz, PL 100 MHz,
-O2, 100'lük grup medyanı / 100). Karar = float gözlem ARM'da → eylem ARM'da; FPGA satırlarında ARM'daki ön
işlem (kapı ağında sayım termometresi, hls4ml'de int8 paketleme) ve AXI-Lite gidiş-dönüşü dahil.
Kaynaklar: results/m2_termo_2026-11-20.csv, m3_lunar_2026-11-20.csv (ilk -O2 koşusu), neon_arm_2026-11-23.csv,
hk_test_2026-11-23.csv; LUT: ooc_kaynak_2026-11-23.csv (kapı ağı, OOC), docs/hk_sonuc.md (hls4ml, yönlendirilmiş).
Test norm: tohum ortalaması ve 0.90'ı geçen tohum (kapı ağı: docs/h1_guven.md; klasik: results/klasik_*.json).
Aynı ağın ARM süresi koşudan koşuya %1-5 oynuyor (ör. LunarLander doğrusal 4 bit 869-916 ns); burada NEON koşusu kullanıldı.

## CartPole

| Politika | Nerede | Boyut | LUT | Test norm | Karar (ns) | En hızlıya oran |
|---|---|---|---|---|---|---|
| doğrusal float | ARM skaler | 8 MAC | - | 1.000, 5/5 | 124 | 1.00x |
| doğrusal 4 bit | ARM skaler | 8 MAC | - | 1.000, 5/5 | 331 | 2.66x |
| kapı ağı 2x32 (yeten en küçük) | ARM skaler | 63 kapı | - | 0.999, 5/5 | 457 | 3.68x |
| doğrusal 4 bit (hls4ml) | FPGA, W=1 | 8 MAC | 195 | 1.000, 5/5 | 723 | 5.81x |
| kapı ağı 2x32 (yeten en küçük) | FPGA, W=2 | 63 kapı | 156 | 0.999, 5/5 | 900 | 7.24x |
| kapı ağı 2x1024 | FPGA, W=2 | 1980 kapı | 1781 | 0.993, 5/5 | 900 | 7.24x |
| kapı ağı 2x1024 | ARM skaler | 1980 kapı | - | 0.993, 5/5 | 5780 | 46.50x |

## Acrobot

| Politika | Nerede | Boyut | LUT | Test norm | Karar (ns) | En hızlıya oran |
|---|---|---|---|---|---|---|
| doğrusal float | ARM skaler | 18 MAC | - | 0.989, 5/5 | 456 | 1.00x |
| kapı ağı 2x48 (yeten en küçük) | ARM skaler | 92 kapı | - | 0.973, 5/5 | 595 | 1.30x |
| doğrusal 4 bit | ARM skaler | 18 MAC | - | 0.982, 5/5 | 649 | 1.42x |
| doğrusal 4 bit (hls4ml) | FPGA, W=2 | 18 MAC | 263 | 0.982, 5/5 | 1200 | 2.63x |
| kapı ağı 2x48 (yeten en küçük) | FPGA, W=3 | 92 kapı | 192 | 0.973, 5/5 | 1224 | 2.68x |
| kapı ağı 2x1024 | FPGA, W=3 | 2011 kapı | 1778 | 0.996, 5/5 | 1224 | 2.68x |
| kapı ağı 2x1024 | ARM skaler | 2011 kapı | - | 0.996, 5/5 | 6242 | 13.68x |

## LunarLander

| Politika | Nerede | Boyut | LUT | Test norm | Karar (ns) | En hızlıya oran |
|---|---|---|---|---|---|---|
| doğrusal float | ARM NEON | 32 MAC | - | 0.996, 5/5 | 533 | 1.00x |
| doğrusal 4 bit | ARM skaler | 32 MAC | - | 1.004, 5/5 | 916 | 1.72x |
| MLP 32 gizli, 8 bit | ARM NEON | 384 MAC | - | 1.005, 3/3 | 1278 | 2.40x |
| MLP 32 gizli, 8 bit (hls4ml) | FPGA, W=2 | 384 MAC | 8395 | 1.005, 3/3 | 1382 | 2.59x |
| doğrusal 4 bit (hls4ml) | FPGA, W=2 | 32 MAC | 479 | 1.004, 5/5 | 1382 | 2.59x |
| kapı ağı 2x256 (yeten en küçük) | FPGA, W=4 | 503 kapı | 581 | 0.934, 5/5 | 1562 | 2.93x |
| kapı ağı 2x1024 | FPGA, W=4 | 2009 kapı | 1862 | 0.973, 5/5 | 1562 | 2.93x |
| kapı ağı 2x256 (yeten en küçük) | ARM skaler | 503 kapı | - | 0.934, 5/5 | 2050 | 3.84x |
| MLP 32 gizli, 8 bit | ARM skaler | 384 MAC | - | 1.005, 3/3 | 3718 | 6.97x |
| kapı ağı 2x1024 | ARM skaler | 2009 kapı | - | 0.973, 5/5 | 6951 | 13.03x |

## Okuma

- Her görevde en hızlı karar ARM'daki doğrusal politika. Üç görevin hiçbiri doğrusal olmayan bir politika gerektirmiyor.
- FPGA kararı ağ boyutundan bağımsız (görev başına sabit: kelime sayısı W'ye bağlı). ARM'daki kapı ağı süresi kapı
  sayısıyla doğrusal artıyor. Kesişim (ölçülen iki komşu ağ arasında doğrusal): CartPole ~241, Acrobot ~274, LunarLander ~403 kapı (figs/kesisim.png).
- Yeten en küçük kapı ağı CartPole ve Acrobot'ta kesişimin altında (ARM önde), LunarLander'da üstünde (FPGA 1.31x önde;
  sınır kırılgan, docs/k_tarama_sonuc.md).
- 2x1024'te FPGA 4.5-6.4x önde; ama bu ağlara bu görevlerde gerek yok.
- hls4ml IP'leri de aynı tabloya düşüyor: karar süresinin çoğu ARM'daki int8 paketleme + AXI (docs/hk_sonuc.md).
