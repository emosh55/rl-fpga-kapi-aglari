# Swing-up 8 bit MLP 16 kartta, FPGA ve ARM: sonuç

Koşular: Vivado 2026-12-03 Türkiye saatiyle ~00:20-00:33, kart ~00:48 (2026-12-02 21:20-21:48 UTC). Ön tahmin bu
koşulardan önce yazıldı ve değiştirilmedi: `docs/suk_tahmin.md` (114d0bc).

- Ağ `swingup_K-16_b8_s0` (5 → 16 → 2, 8 bit, 112 MAC). Çekirdek `hk_su_16_v` (gen/gen_mlp_v.py, g1 1, p2 8) + kabuk
  `axi_pbk_su_16_v`, @0x43C00000, FCLK0 100 MHz. Vivado projesi C:/fpga/suk (kaynak C:/fpga/suv), platform arty_suk,
  uygulama suk_test, -O2, `m` kitaplığı bağlı; derleme uyarısız.
- Ham seri çıktı `results/suk_2026-12-02.txt`, Vivado sayıları `results/suk_vivado_2026-12-02.csv`.
- Süreler 100'lük grupların medyanı / 100.

## Özet

- Kartta 400 altın vektörde ve 10.240 rastgele gözlemde 0 hata. Kapalı döngüde 100 bölüm × 500 adımın hiçbirinde FPGA
  eylemi ARM'dan ayrılmadı. Ortalama ödül üç yolda da Python'la aynı (445,2718), 83/100 bölüm Python'la bit bit aynı.
- Karar (gözlemden eyleme): FPGA **1.163,0 ns**, aynı ağın NEON'u **872,5 ns**. ARM aynı ağda 1,33 kat hızlı.
- ARM'ın en hızlı yeterli politikası float 8 (56 MAC) NEON'da **575,3 ns**: FPGA'dan **2,02 kat** hızlı. Float 8'in bir
  tohumu sınırda (0,901); 5/5 tohumu 1,000 olan float 16 da NEON'da 858,6 ns, FPGA'dan 1,35 kat hızlı. Kural: swing-up
  satırının kazananı **ARM**.
- Döngü adımı (fizik + gözlem + karar + ödül): FPGA 1,91 µs, NEON 1,56 µs, skaler 2,13 µs.
- 15 tahminin 14'ü tuttu. Tutmayan K3: FPGA ağ süresi 720,3 ns, aralığın üst sınırı 720 ns. Sebebi ikinci yoklama
  okuması (aşağıda); maliyet modeli bu yapılandırmada veri yolunu %12 eksik öngördü (ölçüm modelin %13,6 üstünde).

## Vivado (pbk.tcl, guvenlik_kontrol.tcl, pbkb_bitstream.tcl)

| | Tahmin | Ölçülen | Sonuç |
|---|---|---|---|
| V1 xsim | GECTI, 400 vektör 0 hata, sayaç 21 | GECTI, 0 hata, sayaç 21-21 | TUTTU |
| V2 DSP | 32-46 | 44 | TUTTU |
| V3 LUT | bütün tasarım 900-2.200, çekirdek + kabuk 500-1.800 | 1.089, 716 | TUTTU |
| V4 zamanlama | WNS +1,0..+5,0 ns, WHS > 0 | WNS +1,940, WHS +0,078 | TUTTU |
| V5 güvenlik ve güç | GECTI, 1,39-1,50 W | GECTI (PL portu 0, DRC 0, Tj 41,6 °C), 1,439 W | TUTTU |

- 44 DSP: 32'si çekirdeğin çarpmaları; kalan 12'yi Vivado, Pendubot'ta olduğu gibi boştaki DSP'lere toplayıcı olarak
  koydu (dökümü alınmadı).
- Pendubot 64 çekirdeğiyle karşılaştırma: LUT 2.530 → 1.089, DSP 80 → 44, güç 1,521 → 1,439 W.

## Kart (suk_test)

| | Tahmin | Ölçülen | Sonuç |
|---|---|---|---|
| K1 doğruluk | 0 hata; 10.240 rastgele FPGA = ARM, zaman aşımı 0 | 400 altın: paketleme, eylem, 2 puan, ARM, NEON 0 hata; 3 ARM ağında 0 hata, NEON = skaler; FPGA = ARM 0 fark, zaman aşımı 0 | TUTTU |
| K2 sayaç, yoklama | 21 çevrim, en çok 1-3 okuma | 21-21, en çok 2 | TUTTU |
| K3 FPGA ağ | 620-720 ns | 720,3 | **TUTMADI** (0,3 ns üstünde) |
| K4 FPGA karar, paketleme | 1.000-1.250; 400-520 | 1.163,0; 462,0 | TUTTU |
| K5 aynı ağ ARM | NEON 650-1.150, skaler 1.300-2.400 | 872,5; 1.417,0 | TUTTU |
| K6 float rakipler | float 8 NEON 550-1.100 / skaler 500-1.400; float 16 NEON 700-1.300 / skaler 900-2.300 | 575,3 / 896,2; 858,6 / 1.538,5 | TUTTU |
| K7 kapalı döngü | 0 fark, ödül FPGA = ARM = NEON 100/100, raydan çıkan 0, ödül Python'un %1 içinde | 0 fark, 100/100, 100/100, 0, aynı (445,2718) | TUTTU |
| K8 döngü adımı, fizik | FPGA 1,6-2,4 µs, NEON 1,3-2,2 µs, fizik 450-900 ns | 1,914; 1,557; 652 | TUTTU |
| S1 FPGA / aynı ağ NEON | 1,0-1,6 | 1,33 | TUTTU |
| S2 ARM'ın en hızlısı F'den en az %10 hızlı | | float 8 NEON 575 ns = 0,49·F | TUTTU |

### Süreler (ns)

| Yol | Ağ | MAC | Karar |
|---|---|---|---|
| FPGA (paketleme 462,0 + ağ 720,3) | 8 bit 16 | 112 | 1.163,0 |
| ARM NEON | 8 bit 16 | 112 | 872,5 |
| ARM skaler | 8 bit 16 | 112 | 1.417,0 |
| ARM NEON | float 8 | 56 | **575,3** |
| ARM skaler | float 8 | 56 | 896,2 |
| ARM NEON | float 16 | 112 | 858,6 |
| ARM skaler | float 16 | 112 | 1.538,5 |

- Bu boyutta float NEON, 8 bit NEON kadar hızlı (16'da 858,6 ve 872,5). 8 bitin giriş nicemlemesi (beş bölme ve
  yuvarlama) küçük ağda float'ın MAC farkını kapatıyor.
- Döngü adımı: fizik 652 ns (Euler, cos/sin). FPGA döngüsü 1.913,8, NEON 1.556,9, skaler 2.132,3 ns.

## K3 neden tutmadı: ikinci yoklama okuması

Maliyet modeli veri yolunu T_yol ≈ 212·W + max(199, t_PL) ile veriyor: W = 2 ve t_PL = 21 çevrim = 210 ns için 634 ns.
Ölçülen ağ süresi 720,3 ns, model %12 eksik; ölçüm/model − 1 = +%13,6 (raporun Tablo 4 biçimi). Pendubot çekirdeklerinde (t_PL 450 ve 1.260 ns) fark %3'tü.

Sebep büyük olasılıkla yoklamanın taneli olması. Son yazmadan sonraki ilk okuma, valid bitini hesap bitmeden (210 ns'den önce) örnekliyor; "hazır değil" dönüyor ve ikinci bir okuma gerekiyor (kartta da benzetimde de en çok 2 okuma). Model ise t_PL bir okumadan uzunsa yalnızca t_PL kadar bekleme sayıyor. Fazlalık 86 ns, yani tam bir okumanın (~200 ns) yarısından az; okumaların yazmalarla ne kadar örtüştüğü ölçülmedi. Bu yapılandırma, modelin "kurulmadığı yapılandırmada en çok %3,4" iddiasına karşı yeni bir örnek: t_PL bir okuma süresinin hemen üstündeyken model veri yolunu %12 eksik öngördü (+%13,6). Kazanan yol yine de doğru öngörüldü.

## Ne anlama geliyor

1. Swing-up'ta ARM kazanıyor; kazanan, modelin öngördüğü gibi kesişimin altında kalan küçük bir politika. Yeten en
   küçük 8 bit ağ (112 MAC) MLP–NEON kesişiminin (CartPole ~160, Acrobot ~234 MAC) altında; float rakipler ise daha da
   hızlı. Rapordaki swing-up satırları artık ölçüm.
2. FPGA kararının yaklaşık %40'ı paketleme (462 ns), %44'ü veri yolu (~510 ns), %18'i PL hesabı (210 ns); ayrı ölçülen parçaların toplamı 1.182 ns, birlikte ölçülen karar 1.163 ns. PL'deki hesap 112 MAC
   için ARM'daki NEON hesabından kısa, ama gözlemi taşımanın bedeli bunu siliyor: bu, raporun ana bulgusunun bir kez
   daha görüldüğü yer.
3. Pendubot float 16 sonucuyla birlikte (`docs/pb_f16_sonuc.md`): beş görevin hiçbirinde FPGA, ARM'ın en hızlı yeterli
   politikasını açıkça geçmiyor. Pendubot nominalde başa baş, dayanıklılık hedefinde ARM float 16 önde.
