# Pendubot float 16 kartta, yalnızca ARM: ön tahmin

Yazıldığı an: 2026-12-02, kart koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuç `docs/pb_f16_sonuc.md`.

## Neden

Dış değerlendirme (2026-12-02) raporun karar tablosunda bir eksik buldu: nominal Pendubot'ta ölçütü float 16 gizli
birimli MLP de geçiyor (240 MAC, test 0,979, 5/5; dayanıklılık tek ölçümde 0,678, 8 bit 64'ün 0,639'undan yüksek),
ama ARM süresi hiç ölçülmedi. Karar tablosu FPGA'yı (8 bit 64 DSP çekirdeği, 1.441 ns) aynı 8 bit ağın NEON
sürümüne (2.108 ns) karşı kazanan gösteriyor. ARM'ın kendi en ucuz yeterli politikası float 16 olabilir.

## Ne ölçülüyor

Program `sw/pb_arm.c` (önceki ARM-only koşularla aynı), platform arty_ps (bitstream yok), -O2, `m` kitaplığı bağlı.
Veri `gen/out/pbf16` (`python gen/gen_pb_kart.py --out gen/out/pbf16 --aglar 16_b0 16_b8_m 64_b8_m 64_b0 --hil 16_b0
64_b8_m`), paket `paketler/sw/pb_f16.zip` (21 dosya).
- Dört ağ, `pendubot_t6`, tohum 0: float 16 (yeni), 8 bit 16, 8 bit 64, float 64. Son üçü önceki koşularda ölçüldü,
  çapa olarak tekrar ölçülüyor.
- Karar süresi (ARM belleğindeki float gözlemden eyleme), skaler C ve NEON; 100'lük grupların medyanı / 100.
- Kapalı döngü (fizik ARM'da, 100 test tohumu 20000-20099, 1000 adım): float 16 (ana ağ) ve 8 bit 64.

Bilgisayarda denetim (`python gen/check_pb_arm.py --out gen/out/pbf16`, GEÇTİ):
- x86 (Python'la aynı glibc): fizik 500/500, kapalı döngü iki politikada 100/100 bölüm birebir; float 16 ortalama
  ödül 850,4996 = eğitimdeki test_R, başarı 100/100.
- qemu-arm (ARM glibc): 4 ağın 200 altın gözleminde skaler ve NEON 0 hata, 10.240 rastgele gözlemde NEON = skaler.
  Fizik 499/500 birebir (ARM glibc sin/cos'u son bitte farklı); bu yüzden denetimin qemu ölçütü %98'e gevşetildi,
  x86 ölçütü birebir kaldı. Float 16 kapalı döngüsü 59/100 bölümde birebir, başarı 100/100 aynı.

## Tahminler

Dayanak: `docs/pb_arm_sonuc.md` ve `docs/pb_gurbuz_arm_sonuc.md` (aynı kod üreteci).
- Float NEON, iki ölçülmüş float ağdan (64: 4.044 ns, 288 dörtlü vmla; 32x32: 5.339 ns, 400 dörtlü vmla) doğrusal:
  sabit ~704 ns + dörtlü vmla başına ~11,6 ns. Float 16'da 72 dörtlü vmla (6x4 + 16x3) → ~1.540 ns.
- Başka bir yol: 8 bit 16 / 8 bit 64 oranı (1.206 / 2.105 = 0,57) float 64'e uygulanırsa ~2.300 ns. Bu üst sınır,
  çünkü 8 bitin sabit yükü (giriş nicemleme) float'ta yok.
- Float skaler: aynı boyutta float/8 bit skaler oranı 0,97-1,09 (64 ve 32x32) → 8 bit 16'nın 3.092 ns'si ile
  ~3,0-3,4 µs.

Tahminler:
- **F1. Doğruluk.** 4 ağın 200 altın gözleminde skaler ve NEON 0 hata; 10.240 rastgele gözlemde NEON = skaler; NEON
  kapalı döngüsü skalerle 100/100 bölümde aynı.
- **F2. Float 16, NEON karar süresi: 1.100-2.300 ns** (merkez ~1.550 ns).
- **F3. Float 16, skaler karar süresi: 2.600-3.600 ns.**
- **F4. Çapalar önceki ölçümlerin %5 içinde.** NEON: 8 bit 16 1.206, 8 bit 64 2.105-2.136, float 64 4.044 ns.
- **F5. Kapalı döngü.** Float 16 kartta 97-100/100 başarılı, ortalama ödül Python'un (850,50) %1 içinde.
- **F6. FPGA ile karşılaştırma (asıl soru).** Kestirimin merkezi FPGA'nın 1.441 ns'sine çok yakın; sonucu önceden
  bilmiyoruz. Olasılık kabaca: float 16 NEON'un 1.441 ns'nin altında kalması %40.

## Karar kuralı (koşudan önce sabit)

- float 16 NEON < 1.300 ns (FPGA'dan %10'dan fazla hızlı): nominal Pendubot satırının kazananı ARM (float 16) olur.
  Rapor buna göre değişir: FPGA'nın Pendubot'taki üstünlüğü yalnızca aynı 8 bit ağa karşı ve dayanıklılık hedefinde
  (64x32 FPGA 2.281 ns, ölçülen tek gürbüz float rakip float 64 NEON 4.044 ns) kalır.
- 1.300-1.585 ns (±%10): başa baş. Nominal satırda kazanan yazılmaz; iki süre yan yana verilir.
- > 1.585 ns: FPGA en ciddi rakibine karşı da kazanır; oran karar tablosuna yazılır.
- Not: float girişin normalizasyonu bölmeyle yapılıyor (Python'la bit bit aynı olsun diye). Tersiyle çarpmak birkaç
  on ns kazandırabilir ama altın denetimini bozar; bu koşuda denenmiyor, sonuç bölümünde sınır olarak yazılır.
