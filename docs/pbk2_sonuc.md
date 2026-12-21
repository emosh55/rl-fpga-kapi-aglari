# Gürbüz Pendubot 64x32, elle yazılmış Verilog çekirdeği kartta: sonuç

Koşular 2026-11-29, Türkiye saatiyle 13:40-14:00 (Vivado, güvenlik, bitstream, kart). Beklenti koşudan önce 24df564 ve
8992a7c commit mesajlarına yazıldı.

- Ağ `pendubot_t6r_K-64x32_b8_m_s0` (6 → 64 → 32 → 9, 8 bit, 2.720 MAC). Dayanıklılık eşiğini (0,659) geçen iki 8 bit
  ağdan küçüğü (0,678).
- Çekirdek `hk_pb_6432_v` (66 DSP, 119 çevrim) + kabuk `axi_pbk_pb_6432_v`, @0x43C00000, FCLK0 100 MHz. Vivado projesi
  C:/fpga/pbk2 (kaynak C:/fpga/pbv2), platform arty_pbk2, uygulama pbk6432, -O2, `m` kitaplığı bağlı. Kart programı
  64 çekirdeğiyle aynı `sw/pbk_test.c`.
- Ham çıktı `results/pbk6432_2026-11-29.txt`, Vivado sayıları `results/pbk6432_vivado_2026-11-29.csv`.

## Özet

- Beklentilerin hepsi tuttu. FPGA kararı 2.281 ns, beklenti 2.251 ± 100 ns (64'ün ölçülen 1.441 ns'si + 81 çevrim).
- FPGA aynı ağın NEON'undan 1,73 kat, ARM skalerden 9,9 kat hızlı. 64 ağında bu oranlar 1,46 ve 7,5'ti: ağ büyüdükçe
  FPGA'nın payı artıyor, çünkü FPGA'da yalnızca çekirdek süresi uzuyor, paketleme ve AXI sabit kalıyor.
- Döngü adımı FPGA'yla 9,21 µs, NEON'la 10,84 µs (%15 kısa). 64'te fark %6'ydı.
- Bütün tasarım 3.400 LUT (%19), 66 DSP (%83), WNS +0,502 ns, Vivado güç tahmini 1,478 W.

## Tahminlerle karşılaştırma

| | Beklenti | Ölçülen | Sonuç |
|---|---|---|---|
| xsim | GECTI, sayaç 126 | 400 vektör 0 hata, sayaç 126-126 | TUTTU |
| DSP | 66 | 66 | TUTTU |
| Zamanlama | WNS > 0 | WNS +0,502, WHS +0,036 ns | TUTTU |
| Kart doğruluk | 0 hata | 400 altın: paketleme, eylem, 9 puan, ARM, NEON 0 hata; 10.240 rastgele FPGA = ARM | TUTTU |
| PL sayacı | 126 | 126-126 (en çok 8 okuma) | TUTTU |
| FPGA karar | 2.151-2.351 ns | 2.281,1 ns | TUTTU |
| NEON karar | 3.500-4.600 ns | 3.944,4 ns (ARM-only koşusunda 3.936,5) | TUTTU |

- Ağ süresi 64'e göre 840 ns uzadı (900 → 1.741). 81 çevrim 810 ns; kalan ~30 ns fazladan yoklama okumaları (en çok 8,
  64'te 3).
- 64 çekirdeğinde Vivado boştaki 12 DSP'ye toplayıcı koymuştu (80 DSP). Burada 66'da kaldı; boşta 14 DSP olduğu halde bunu
  yapmadı. Sebebi incelenmedi, doğruluğu ve süreyi etkilemiyor.
- WNS 64'teki +1,561'den +0,502'ye indi. 100 MHz'de hâlâ pozitif, ama bundan büyük bir ağda (ör. 64x64) zamanlama
  sınırına yaklaşılır.

## Kapalı döngü

| Yol | Ort. ödül kart | Python | Başarı kart | Python | Döngü adımı |
|---|---|---|---|---|---|
| FPGA | 873,96 | 874,44 | 99 | 100 | 9,21 µs |
| ARM NEON | 873,96 | 874,44 | 99 | 100 | 10,84 µs |
| ARM skaler | 873,96 | 874,44 | 99 | 100 | 29,60 µs |

- Denetimli FPGA döngüsünde 100 × 1.000 adımın hiçbirinde FPGA eylemi ARM skalerden ayrılmadı. Ödüller üç yolda bit bit
  aynı.
- Python'la fark ve tek düşen bölüm (20026) ARM-only koşusundakiyle aynı: kartın cos/sin'i son bitte farklı
  (`docs/pb_gurbuz_arm_sonuc.md`).
- RK4 adımı 6.178 ns (ARM-only koşusunda bu ortamın durumlarıyla 6.168).

## Gecikme-dayanıklılık grafiği

`figs/gecikme_dayaniklilik.png` (`analysis/gecikme_dayaniklilik.py`): x ekseni kartta ölçülen karar süresi, y ekseni
100 Hz dayanıklılık puanı (her tohumda 8 ölçümün ortalaması, nokta 5 tohumun ortalaması, çubuk tohum aralığı).

- Eşiği geçen en küçük 8 bit ağ (64x32) NEON'da 3,94 µs, FPGA'da 2,28 µs. FPGA'daki 64x32, NEON'daki 64'ten (2,14 µs)
  yalnızca 0,14 µs uzun, ama dayanıklılık puanı 0,472 yerine 0,678.
- Bütün süreler 100 Hz'in 10 ms'lik kontrol aralığının (500 Hz'de 2 ms) çok altında, yani bu görevde karar süresi
  kontrolü sınırlamıyor. FPGA'nın kazancı burada işlemci zamanı ve enerji tarafında; enerji henüz ölçülmedi.
