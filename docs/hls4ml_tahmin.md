# hls4ml klasik ağ IP'leri: ön kayıtlı tahmin (2026-11-23, sentezden önce)

Bu dosya laptopta Vitis HLS ve Vivado sentezi koşmadan önce yazıldı ve koşudan sonra değiştirilmeyecek. Sonuçlar
docs/hls4ml_sonuc.md'ye yazılacak.

## Soru
H3'ün 2. adımı. Kapı ağlarını FPGA'da klasik ağların FPGA hâliyle karşılaştırmak gerekiyor: aynı görevi çözen doğrusal
politika ya da küçük MLP, hls4ml ile FPGA'ya konduğunda kaç LUT harcıyor, kaç çevrimde karar veriyor?

## Kurulum
- 12 nicemli klasik ağ (tohum 0; her görevde lin b4, lin b8, küçük ve büyük MLP b8; LunarLander'da 64x64 b8 de var).
  Float ağlar çevrilmedi.
- Çeviri `gen/hls4ml_cevir.py`: hls4ml 1.3.0, Vitis arka ucu, io_parallel, Latency stratejisi, ReuseFactor 1,
  xc7z010clg400-1, 10 ns. Türler eğitimdekiyle birebir (giriş ap_fixed<8,3>, ağırlık JSON'daki tür, sapma
  ap_fixed<16,6>, birikeç ap_fixed<32,16>, ReLU sonrası ap_ufixed AP_RND/AP_SAT).
- **Doğruluk bulutta denetlendi:** 12 ağın hepsinde 10.000 rastgele gözlemde hls4ml C benzetiminin puanları tamsayı
  başvurusuyla (kartta 200 altın gözlemle doğrulanmış C koduyla aynı) birebir: puan farkı 0. Negatif deneme: ReLU
  sonrası AP_RND yerine AP_TRN yapınca denetim KALDI.
- Laptopta yalnızca sentez: `hls_hepsi.bat` (Vitis HLS 2024.1, C sentezi; csim/cosim yok), sonra `hw/hls_ooc.tcl`
  (Vivado 2024.1, out-of-context, 100 MHz; kapı ağı tablosuyla aynı ayarlar). Paket `gen/hls4ml_paket.py`.
- **Karşılaştırma uyarısı:** hls4ml çekirdeklerinde AXI-Lite kabuğu ve argmax yok. Kapı ağı IP'lerinin OOC sayılarında
  bunlar vardı (yaklaşık 100 LUT, docs/ooc_sonuc.md). Kabuk sonra eklenecek (aynı kayıt haritası).

## Tahminler

### Sentez
- Vitis HLS 11 ağda C sentezini tamamlar, hepsinde II = 1 ve tahmini saat < 10 ns.
- LunarLander 64x64 b8 (4864 MAC) en zor olanı: HLS uzun sürer (> 30 dk) ya da sentezlense de cihaza sığmaz.
- Sentezlenen her ağda sentez sonrası WNS > 0 (100 MHz tutar).

### LUT (OOC, kabuksuz çekirdek)
Çarpımlar sabitle (ağırlıklar sabit) olduğu için LUT'a gider. Kural: b4 ağırlıkta MAC başına 3-15 LUT, b8'de 7-35 LUT
(toplama ağacı dahil). Sıfır ağırlıklar budanıyor, bu yüzden sıfır olmayan MAC sayısı kullanıldı.

| Ağ | Sıfır olmayan MAC | LUT tahmini |
|---|---|---|
| CartPole lin b4 | 7 | 20-150 |
| CartPole lin b8 | 8 | 60-300 |
| Acrobot lin b4 | 8 | 25-170 |
| Acrobot lin b8 | 17 | 120-600 |
| LunarLander lin b4 | 20 | 60-350 |
| LunarLander lin b8 | 32 | 220-1100 |
| CartPole 16 b8 | 95 | 700-3300 |
| Acrobot 16 b8 | 139 | 1000-4900 |
| CartPole 16x16 b8 | 347 | 2400-12000 |
| LunarLander 32 b8 | 379 | 2700-13000 |
| Acrobot 16x16 b8 | 399 | 2800-14000 |
| LunarLander 64x64 b8 | 4660 | 33000-160000: sığmaz (cihaz 17.600 LUT) |

- DSP: b4 ağlarda 0. b8 ağlarda tahmin yok; Vitis HLS bazı 8x8 çarpımları DSP48'e koyarsa LUT aralığın altına düşebilir,
  sonuçta ayrıca yazılacak.
- Gecikme (HLS raporu, 10 ns çevrim): doğrusal 1-3 çevrim, tek gizli katman 2-5, iki gizli katman 3-7. Hepsi kapı
  ağının 4 çevriminden en çok 2 kat uzun ya da kısa; yani hesaplama süresi (10-70 ns) karar süresinde ihmal edilir.

### Kapı ağlarıyla kıyas (kaynak)
- Her görevin yeten en küçük klasik ağı lin b4 (docs/h3_arm_sonuc.md). Yeten en küçük kapı ağları (K=16, OOC, kabuk
  dahil): CartPole 2x32 t3 156 LUT, Acrobot 2x48 t3 192, LunarLander 2x256 t8 581.
- Tahmin: CartPole ve Acrobot'ta lin b4 çekirdeği ile kapı ağı çekirdeği (kabuk hariç yaklaşık 60 ve 90 LUT) aynı
  mertebede (birbirinin 3 katı içinde). LunarLander'da lin b4 çekirdeği kapı ağı çekirdeğinden (yaklaşık 490 LUT) küçük.
- Yani kaynak açısından kapı ağı bu görevlerde klasik doğrusal politikaya üstünlük sağlamaz.

### Karar süresi (hesap; kart koşusu sonraki adım, bu koşuda ölçülmüyor)
- Giriş 8 bitlik nicemli tamsayı olarak paketlenir: CartPole 4 x 8 = 32 bit (1 kelime), Acrobot 48 bit (2), LunarLander
  64 bit (2). Kapı ağlarında W = 2 / 3 / 4 idi. Argmax kabukta yapılırsa tek okuma yeter.
- FPGA gidiş-dönüşü D6 / M2 ölçümlerinden: W=1 yaklaşık 420 ns, W=2 yaklaşık 630 ns. ARM'da giriş nicemlemesi (H3 ARM
  ölçümünden boyut başına 30-52 ns) eklenince: CartPole 540-640 ns, Acrobot 810-950 ns, LunarLander 870-1050 ns.
- ARM'daki en hızlı doğrusal karar 124 / 456 / 533 ns (docs/neon_sonuc.md). Tahmin: **üç görevde de doğrusal politika
  ARM'da, hls4ml IP'sinden hızlı** (H3 kural 1, hls4ml ile de tutar).
- MLP'lerde yön ters: ARM NEON süresi MAC ile büyür (CartPole 16x16 986 ns, LunarLander 32 b8 1278 ns), FPGA süresi
  sabit kalır. Ama bu görevler MLP gerektirmiyor.
