# Swing-up 8 bit MLP 16 kartta, FPGA ve ARM: ön tahmin

Yazıldığı an: 2026-12-02, Vivado ve kart koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuç `docs/suk_sonuc.md`.

## Neden

Dış değerlendirmenin (2026-12-02) üçüncü önceliği: raporda swing-up'ın ARM ve FPGA süreleri yalnızca modelden
geliyordu. Swing-up, doğrusal politikanın kaldığı ve en küçük yeterli 8 bit ağın 16 nöronlu MLP olduğu görev
(5 → 16 → 2, 112 MAC, 5/5 tohum geçiyor). Bu koşu aynı ağı FPGA'da (elle yazılmış DSP çekirdeği) ve ARM'da (skaler C
ve NEON) ölçüyor. ARM tarafında swing-up'ta ölçütü geçen en küçük float ağlar da var: float 8 (56 MAC) ve float 16
(112 MAC).

## Ne ölçülüyor

- Üretim `python gen/gen_suk.py --dogrula 20000 --zip`. Çekirdek `hw/ip/suv/hk_su_16_v.v` (gen/gen_mlp_v.py,
  Pendubot çekirdeğinin aynı üreteci; g1 1, p2 8: 16 + 16 = 32 DSP). Kabuk `hw/ip/suk/axi_pbk_su_16_v.v` ve
  testbench `hw/tb/tb_pbk_su_16_v.v` (gen/gen_pbk.py, Pendubot'la aynı kabuk; D=5, W=2, 2 eylem).
- Vivado: Pendubot'un betikleri değişmeden (hw/pbk.tcl, guvenlik_kontrol.tcl, pbkb_bitstream.tcl). Proje C:/fpga/suk,
  kaynak C:/fpga/suv, IP @0x43C00000, FCLK0 100 MHz. Paket `paketler/hw/suk_vivado.zip`.
- Kart: platform arty_suk, uygulama suk_test (`sw/suk_test.c`), -O2, `m` kitaplığı bağlı. Paket
  `paketler/sw/suk_vitis.zip` (17 dosya).
- Ağlar (tohum 0): k0 `swingup_K-16_b8_s0` (FPGA'daki ağ), k1 `swingup_K-8_b0_s0` (float 8), k2
  `swingup_K-16_b0_s0` (float 16). Süreler 100'lük grupların medyanı / 100.
- Kapalı döngü: fizik ARM'da (train/swingup.py `step_state` ile aynı işlem sırası), 100 test bölümü (20000-20099),
  500 adım. Önce denetimli FPGA döngüsü (her adımda FPGA eylemi ARM skalerle karşılaştırılır), sonra FPGA, ARM skaler ve
  NEON döngüleri ayrı ayrı.

Bulutta denetim (`python gen/check_suk.py`, GEÇTİ):
- Çekirdek tek başına iverilog'da 20.000 rastgele girdide 0 hata, gecikme 17 çevrim.
- iverilog, kabuk + gerçek çekirdek: 400 altın vektör 0 hata, PL sayacı 21-21 çevrim, en çok 6 okuma (benzetimde
  okumalar sık, kartta seyrek).
- x86 (Python'la aynı glibc): ARM skaler kapalı döngü 100/100 bölümde ödül ve bölüm süresi Python'la birebir, ilk
  bölümün eylem dizisi 500 adımın tamamında aynı. Ortalama ödül 445,2718 = eğitimdeki test_R.
- qemu-arm (kartın derleme bayrakları, NEON dahil): 400 altın vektörde paketleme, ARM ve NEON 0 hata; üç ağın 200
  altın gözleminde skaler ve NEON 0 hata; 10.240 rastgele gözlemde NEON = skaler; NEON kapalı döngüsü skalerle
  100/100 aynı.
- Kart derlemesi (FPGA ve süre kısmı) uyarısız derlendi.
- Python'da üç ağın ortalama ödülü eğitimdeki test_R ile aynı: 16 b8 445,2718, float 8 445,3697, float 16 445,5834;
  hiçbir bölümde araba raydan çıkmıyor.

## Dayanaklar

- Paketleme (float gözlemi 8 bit kelimeye çevirme) boyut başına 82-96 ns: CartPole D=4 327 ns, Acrobot D=6 578,
  LunarLander D=8 759, Pendubot D=6 567. D=5 → ~410-480 ns.
- Maliyet modeli T_yol ≈ 212·W + max(199, t_PL). W=2, t_PL = 21 çevrim = 210 ns → ~634 ns + yoklama. hls4ml W=2
  IP'lerinde 630,4 ns, Pendubot çekirdeğinde (45 çevrim) 900,2 ns ölçüldü.
- NEON 8 bit 16 nöron: CartPole (D=4, 96 MAC) 633,9 ns, Acrobot (D=6, 144 MAC) 1.114,4 ns. Swing-up ikisinin arasında.
- Skaler 8 bit 16 nöron: CartPole 1.298,7 ns, Acrobot 2.328,6 ns.
- Float NEON (Pendubot'tan): sabit ~700 ns + dörtlü vmla başına ~11,6 ns. Swing-up float 8: 5×2 + 8×1 = 18 dörtlü,
  float 16: 5×4 + 16×1 = 36 dörtlü. Sabit kısım D=5 ve 2 çıkışla Pendubot'tan (D=6, 9 çıkış) biraz küçük olmalı.
- Fizik: CartPole HIL'de Euler adımı 595 ns; swing-up aynı fizik, gözlemde ek cos/sin var.

## Tahminler

### Vivado

- **V1.** xsim'de `tb_pbk_su_16_v` GECTI (400 vektör, 0 hata, sayaç 21).
- **V2.** DSP 32-46: çekirdekteki 32 çarpma DSP48'e gider; Pendubot'ta olduğu gibi Vivado birkaç toplayıcıyı da boş
  DSP'lere koyabilir.
- **V3.** Bütün tasarımın LUT'u 900-2.200; çekirdek + kabuk 500-1.800 (Pendubot 64'te 2.157).
- **V4.** WNS 100 MHz'de +1,0 ile +5,0 ns arasında, WHS > 0.
- **V5.** Güvenlik kontrolü GECTI; Vivado güç tahmini 1,39-1,50 W (Pendubot 80 DSP ile 1,521 W).

### Kart

- **K1. Doğruluk.** 400 altın gözlemde paketleme, FPGA eylemi, 2 puan, ARM skaler ve NEON 0 hata. Üç ARM ağında
  skaler ve NEON 0 hata. 10.240 rastgele gözlemde FPGA = ARM, zaman aşımı 0.
- **K2. Sayaç ve yoklama.** PL sayacı her kararda 21 çevrim, en çok 1-3 okuma.
- **K3. FPGA ağ** (hazır kelimelerle, 2 yazma + yoklama): 620-720 ns.
- **K4. FPGA kararı** (paketleme dahil): 1.000-1.250 ns; paketleme 400-520 ns.
- **K5. ARM, aynı ağ (8 bit 16):** NEON 650-1.150 ns, skaler 1.300-2.400 ns.
- **K6. ARM, float rakipler:** float 8 NEON 550-1.100 ns, skaler 500-1.400 ns; float 16 NEON 700-1.300 ns, skaler
  900-2.300 ns.
- **K7. Kapalı döngü.** Denetimli döngüde 100 × 500 adımda FPGA ≠ ARM 0 adım. Ödül FPGA = ARM skaler 100/100, NEON =
  ARM skaler 100/100. Hiçbir bölümde araba raydan çıkmıyor (0/100). Kartın ortalama ödülü Python'un (445,27) %1
  içinde. Python'la bit bit aynı bölüm sayısı için tahmin yok (kartın newlib cos/sin'i son bitte farklı olabilir;
  Pendubot'ta 0/100, CartPole HIL'de 100/100 idi).
- **K8. Döngü adımı** (fizik + gözlem + karar + ödül): FPGA 1,6-2,4 µs, NEON 1,3-2,2 µs. Fizik adımı 450-900 ns.

### Asıl soru: swing-up'ta kim kazanır

Modelde 112 MAC, MLP ile NEON arasındaki kesişimin (CartPole 160, Acrobot 234 MAC) altında. Bu yüzden ARM'ın
kazanması bekleniyor:
- **S1.** Aynı ağda NEON FPGA'dan hızlı: FPGA kararı / NEON kararı 1,0-1,6 (merkez ~1,25).
- **S2.** ARM'ın en hızlı yeterli politikası (16 b8 NEON, float 8 ya da float 16; skaler ya da NEON) FPGA kararından en
  az %10 hızlı. Olasılık kabaca %80.

## Karar kuralı (koşudan önce sabit)

ARM'ın en hızlı yeterli politikası A, FPGA kararı F olsun.
- A < 0,9·F: swing-up satırının kazananı ARM. Rapor: "Swing-up'ta (112 MAC) FPGA, aynı ağın NEON'undan da ARM'ın en
  hızlı yeterli politikasından da yavaş", oran yazılır. Model tahmini ölçümle değiştirilir.
- 0,9·F ≤ A ≤ 1,1·F: başa baş; kazanan yazılmaz, iki süre yan yana verilir.
- A > 1,1·F: FPGA kazanır. Modelin kesişim noktası yanlış çıkar; Tablo 5'in kesişimleri bu ölçümle yeniden hesaplanır.

V1 ya da K1 tutmazsa kart ölçümüne geçilmez, önce sebep bulunur. Hız tahminleri tutmasa da sonuç kuralla yazılır.
