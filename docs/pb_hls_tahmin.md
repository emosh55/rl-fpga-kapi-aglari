# Pendubot 8 bit 64 nöronlu ağ, hls4ml çekirdek çeşitleri: ön tahmin

Yazıldığı an: 2026-11-27, laptopta sentezden ÖNCE. Bu dosya sonradan değiştirilmez; sonuç `docs/pb_hls_sonuc.md`.

## Ne sentezleniyor

Ağ `pendubot_t6_K-64_b8_m_s0` (6 Nm, 6 → 64 → 9, 8 bit, `--olcek max`; 960 MAC, sıfır olmayan 937). 5/5 tohumla
geçen en küçük 8 bitlik ağ (`docs/pendubot_sonuc.md`). Tam paralel (ReuseFactor 1) sürümü cihaza sığmayabilir:
önceki tabloda (`docs/hls4ml_sonuc.md`) b8 MLP'ler MAC başına 16-28 LUT tuttu. Bu yüzden beş çeşit:

| Kısa ad | 1. katman (6x64) | 2. katman (64x9) | Çarpıcı sayısı (yaklaşık) |
|---|---|---|---|
| pb_64 | Latency RF 1 | Latency RF 1 | 937 (sabit katsayılı) |
| pb_64_l1r16 | Latency RF 1 | Resource RF 16 | 382 sabit + 36 |
| pb_64_r6r8 | Resource RF 6 | Resource RF 8 | 64 + 72 |
| pb_64_r12r16 | Resource RF 12 | Resource RF 16 | 32 + 36 |
| pb_64_r24r32 | Resource RF 24 | Resource RF 32 | 16 + 18 |

Bulutta beşinin de hls4ml C benzetimi tamsayı başvurusuyla (`gen_klasik_c.forward_int`) birebir: 10.000 rastgele
gözlemde puan farkı 0. Laptopta Vitis HLS 2024.1 + Vivado OOC sentezi, ayarlar önceki tabloyla aynı
(xc7z010clg400-1, 100 MHz).

## Sığma kuralı (şimdiden sabit)

Kart için seçilecek çeşit: aşağıdaki üç koşulu sağlayanlar içinde HLS gecikmesi (çevrim) en küçük olan.
- çekirdek LUT + 700 (AXI kabuğu, argmax, AXI ara bağlantı) ≤ 14.000 (cihazın %80'i),
- DSP ≤ 80,
- OOC WNS > 0.

## Tahminler

- **P1.** Beş HLS sentezi de tamamlanır, beşinde de OOC WNS > 0.
- **P2.** pb_64 (tam paralel) 15.000-25.000 LUT; kurala göre sığmaz.
- **P3.** Resource çeşitlerinde LUT + 60 x DSP, RF büyüdükçe küçülür (r6r8 > r12r16 > r24r32).
- **P4.** En az bir Resource çeşidi 8.000 LUT ve 80 DSP altında kalır.
- **P5.** Gecikme: pb_64 8-15 çevrim, II 1. Resource çeşitlerinde gecikme iki RF'nin toplamı ile toplam + 20 arasında
  (r6r8 14-34, r12r16 28-48, r24r32 56-76), II en büyük RF ile en büyük RF + 2 arasında.
- **P6.** Kurala göre seçilen çeşit pb_64_l1r16 ya da pb_64_r6r8 olur.
