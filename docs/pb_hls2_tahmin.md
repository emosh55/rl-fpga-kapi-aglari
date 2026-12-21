# Pendubot 8 bit 64, hls4ml ikinci çeşit takımı: ön tahmin

Yazıldığı an: 2026-11-27 ~08:15 UTC, laptop koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuç
`docs/pb_hls_sonuc.md` içinde.

## Neden ikinci takım

İlk takımın (docs/pb_hls_tahmin.md) iki Resource çeşidi OOC'de LUT'u aştı: r24r32 18.448 LUT, r12r16 20.214 LUT. İkisinde
de DSP 0 ve WNS < 0 (-2,30 / -0,99 ns). Çipte toplam 17.600 LUT var.

Varsayım: LUT'u yiyen çarpıcılar değil, 1. katmanın çekirdeği.
- 1. katmanda n_in = 6. RF 12 ya da 24 olunca (RF > n_in) hls4ml `DenseResource_rf_gt_nin_rem0` çekirdeğini seçiyor.
- Bu çekirdekte toplayıcının indeksi (`acc[out_index]`, `out_index = outidx[ir] + im*outscale`) her döngü adımında
  değişiyor. HLS bunu sabit olarak çözemiyor ve 64 toplayıcının her birinin önüne geniş çoğullayıcılar koyuyor.
- Dayanak: RF ikiye katlanınca (r12r16 → r24r32) çarpıcı sayısı yarıya inmesine rağmen LUT yalnızca %9 düştü. Yani
  LUT'un büyük kısmı çarpıcı sayısına bağlı değil.

Yeni çeşitler, 1. katmanda RF ≤ n_in (`DenseResource_rf_leq_nin`, toplayıcı indeksi sabit) ya da Latency:
- `pb_64_r6r32`: 1. katman Resource RF 6, 2. katman Resource RF 32.
- `pb_64_r6r16`: 1. katman Resource RF 6, 2. katman Resource RF 16.
- `pb_64_l1r32`: 1. katman Latency RF 1, 2. katman Resource RF 32.

Bulutta üçü de 10.000 gözlemde eğitim C koduyla birebir (puan farkı 0, eylem farkı 0). Laptopta C:\fpga\pb2, aynı
`sentez_hepsi.bat`.

## Tahminler

- **Q1.** r6r32 ve r6r16'nın OOC LUT'u, r12r16'nın (20.214) yarısından az: < 10.100. Varsayım buna dayanıyor.
  Tutmazsa varsayım yanlış.
- **Q2.** r6r32: LUT 4.000-9.000, WNS > 0, HLS gecikmesi 40-52 çevrim, II 32-34.
- **Q3.** r6r16: LUT 5.000-10.000, WNS > 0, HLS gecikmesi 24-36 çevrim, II 16-18.
- **Q4.** l1r32: LUT 8.000-14.000 (1. katmanın 384 sabit çarpımı, önceki Latency ağlarında MAC başına 15-25 LUT),
  HLS gecikmesi 36-46 çevrim, II 32-34.
- **Q5.** Üç çeşitten en az biri sığma kuralını geçer: LUT + 700 ≤ 14.000, DSP ≤ 80, WNS > 0.
- **Q6.** r6r8'in çöküşü 1. katmandaki RF 6'dan değil: r6r32 ve r6r16'nın HLS'i tamamlanır.

Seçim kuralı ilk takımla aynı. Sığanlar arasında HLS gecikmesi en düşük olan seçilir. İki takımın sonuçları birlikte
değerlendirilir.
