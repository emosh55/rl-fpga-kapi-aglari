# HIL sonucu: CartPole kapalı döngü kartta (2026-11-23)

Tahmin önceden kaydedildi: docs/hil_tahmin.md (koşudan önce, 2026-11-20). Ham çıktılar:
results/hil_cartpole_2026-11-23_surum1.txt, _surum2.txt, _surum3_4.txt; özet results/hil_cartpole_2026-11-23.csv.

Kurulum: fizik ARM'da (sw/hil_fizik.h, double, gymnasium 1.x CartPole Euler adımı), karar FPGA'da
(M2 IP'si cp 2x128 t8 s0, 245 kullanılan kapı, @0x43C00000). Platform arty_gn (M2 bitstream'i, yeni bitstream yok),
-O2, newlib libm bağlı (-lm). Test tohumları 20000-20099. Beklenen ödüller gymnasium + Python referansıyla üretildi
(gen/gen_hil.py, 2x128 için ortalama 476.82 = pilot test_R). Süreler 100 bölümün tamamı boyunca ölçülüp adım sayısına
bölündü; "yalnızca fizik" 100'lük grupların medyanı / 100.

## Program sürümleri
- **Sürüm 1:** FPGA ve ARM modu. ARM modu yanlışlıkla sözleşme termometresini (thermo.h, `policy_from_obs`)
  kullanıyordu, FPGA modu ise sayım termometresini. Tahmin iki modda da sayım termometresini varsayıyordu, bu yüzden
  sürüm 1'in ARM süresi tahminle karşılaştırılamaz (hata programdaydı).
- **Sürüm 2 (40ef65b):** ARM = aynı sayım termometresi + aynı ağ (adil). Eski yol ARM_eski olarak kaldı. **kayıt**:
  doğruluk koşusunda kaydedilen eylemleri aynen oynatır. Yörünge aynıdır, karar hesaplanmaz, gözlem yine üretilir.
  Böylece döngü içi karar süresi = mod − kendi kaydı.
- **Sürüm 3 (9f98ff0):** yalnızca ARM'da üç politika daha (her biri kendi kayıt moduyla):
  - yeten en küçük kapı ağı 2x32 t3 (sayım termometresi);
  - H3'ün iki doğrusal politikası: float ve 4 bit (gen/out/klasik).
  Bu üç politika her bölümde 500'e ulaştığı için ödül zayıf bir denetimdir. Bu yüzden her bölümün son durumu da
  Python'la bit bit karşılaştırıldı ve geçme koşulu yapıldı. Kart 3 bölümde son bit farkı buldu ve KALDI dedi
  (aşağıya bakın). Süre ölçülmedi.
- **Sürüm 4 (765ba30):** geçme koşulu tahmin dosyasındaki gibi: her bölümün ödülü beklenenle aynı, adımlarda
  FPGA = ARM_eski, geçersiz okuma 0. Buna yeni ve zorunlu bir koşul eklendi: aynı yörüngeyi paylaşan modların
  (FPGA, ARM, ARM_eski, kayıt; her politika için politika ve kaydı) son durumları kartta birbirine bit bit eşit olmalı.
  Python'dan son durum ve eylem dizisi farkları bilgi olarak yazılır.

## Doğruluk (hepsi GEÇTİ)
- Dört sürümde, bütün modlarda 100 bölümün hepsi beklenen ödülü aldı (2x128: 476.82; 2x32, float ve 4 bit doğrusal:
  500.00).
- FPGA modunda her adımda FPGA kararı = ARM kararı (47.682 adımda fark 0), geçersiz okuma 0, her kararda tek okuma.
- Kartta aynı yörüngeyi paylaşan modların hepsi bit bit aynı son durumda bitti (10 mod, fark 0).
- **Python'dan son bit farkı (bilgi):** 300 politika-bölümünden 3'ünde kartın yörüngesi Python'dakinden ayrıldı:
  - 2x128 bölüm 81 (ilk eylem farkı adım 448);
  - 4 bit doğrusal bölüm 8 (adım 396) ve bölüm 66 (adım 438).
  Ödüller yine aynı (500). Fark, aynı yörüngeyi paylaşan bütün modlarda (FPGA, ARM, ARM_eski, kayıt) aynı bölümde,
  aynı biçimde çıktı ve eylemler ilk 396-448 adımda Python'la birebir aynıydı. Bu yüzden fark kararlardan değil
  fizikten geliyor. Kartta cos/sin newlib'den, Python'da numpy/glibc'den geliyor. Küçük son bit farkları yüzlerce
  adımda birikiyor ve sonunda bir gözlem eşiğin öbür yanına geçiyor.
  - Tahmin dosyası bu durumu önceden "fiziğe ait" diye tanımlamıştı (iki modda aynı bölümler, FPGA != ARM = 0).
  - **Doğrulandı (gen/check_hil_newlib.py, GPU makinesi, 2026-11-23):** newlib'in k_sin.c ve k_cos.c dosyalarıyla
    (sha256 fb43493e9b0b882f..., f0e70a8ac9e9fffc...) Python'da yeniden oynanan 400 politika-bölümünün hepsi kartla aynı
    bitti. Kartın onaltılık yazdığı 3 son durum birebir üretildi, diğer 397 bölüm numpy'li Python ile aynı. Yani kartın
    Python'dan tek farkı libm; kararlar ve fizik formülü bit bit aynı. Çıktı: results/hil_newlib_dogrulama_2026-11-23.txt.
- Bu, 2. ve 3. hafta planındaki M2 kilometre taşının "kartta CartPole HIL = 476.82" maddesini kapatır.

## Süre (ns, adım başına)
Sürüm 4'ün her adımda yaptığı ek denetimler (eylem dizisi işaretçisi) modların hepsine yaklaşık 1-10 ns ekledi;
kayıt 523.9'dan 531.4'e çıktı. Karşılaştırmalar aynı sürüm içinde yapıldı.

| Mod | Sürüm 1 | Sürüm 2 | Sürüm 4 | Döngü içi karar (s4: mod − kayıt) | Ayrı ölçülen karar |
|---|---|---|---|---|---|
| FPGA, 2x128 (sayım) | 1356.2 | 1361.0 | 1362.4 | 831.0 | 900.2 (termo_sonuc) |
| ARM, 2x128 (sayım) | - | 1404.4 | 1404.8 | 873.4 | 917.0 (termo_sonuc) |
| ARM_eski, 2x128 (sözleşme) | 1981.8 | 1981.6 | 1991.7 | 1460.3 | 1496.0 (853.8 + 642.2) |
| ARM, 2x32 t3 (sayım) | - | - | 933.4 | 402.0 | 457.0 (termo_sonuc) |
| ARM, doğrusal float | - | - | 621.0 | 89.6 | 124.3 (h3_arm_sonuc) |
| ARM, doğrusal 4 bit | - | - | 825.9 | 294.5 | 331.2 (h3_arm_sonuc) |
| kayıt (fizik + gözlem) | - | 523.9 | 531.4 (dört yörüngede aynı) | 0 | - |
| yalnızca fizik (medyan) | 600.7 | 594.8 | 594.8 | - | - |

- Sürümler arası tekrar: FPGA modu %0.4 içinde.
- Döngü içi kararlar, ayrı ölçülenlerden 35-70 ns kısa. Kayıt modu gözlem üstüne 3 float toplama ve bir volatile
  yazma yapar (birkaç ns), bu da döngü içi kararları birkaç ns küçük gösterir.
- Döngüdeki fizik + gözlem (523.9) ayrı ölçülen fizikten (594.8) 71 ns kısa. Sebebi ölçülmedi. Olası farklar: ayrı
  ölçümde eylem sırayla 0/1 değişiyor ve her adım bir volatile değişkene yazılıyor.

## Tahminle karşılaştırma (sürüm 2 sayılarıyla)
| Tahmin (hil_tahmin.md) | Ölçüm | Sonuç |
|---|---|---|
| İki modda 100/100 doğru ödül, her adımda FPGA = ARM | 100/100, fark 0 (sürüm 4'te 10 mod) | TUTTU |
| Son bit riski olursa aynı bölümler, iki modda aynı biçimde, FPGA != ARM = 0 | 3 bölüm, bütün modlarda aynı, fark 0 | TUTTU |
| Yalnızca fizik 300-900 ns | 600.7 / 594.8 | TUTTU |
| FPGA modu = fizik + 880-930 ns | 1361.0 − 594.8 = 766.2 (sürüm 1: 755.5) | TUTMADI (aralığın altında) |
| ARM modu = fizik + 900-940 ns | 1404.4 − 594.8 = 809.6 | TUTMADI (aralığın altında) |
| FPGA ve ARM modlarının farkı %5'ten az | adım başına %3.2 (1404.4 / 1361.0) | TUTTU |
| Her kararda tek okuma | en_cok_okuma = 1 | TUTTU |

İki süre tahmini, ayrı ölçülen fizik ve karar sürelerinin döngüde aynen toplanacağını varsayıyordu. Döngüde fizik
71 ns, kararlar 35-70 ns daha kısa sürdü; toplam etki yaklaşık 110-130 ns. Kayıt moduyla düzeltilmiş döngü içi
kararlar da (2x128: 831.0 ve 873.4) tahmin aralıklarının biraz altında kalıyor. Sıralama ve oran tahmini tuttu.
2x32 ve doğrusal modlar tahmin dosyasında yoktu; onlar için ön kayıtlı tahmin yok.

## Sonuç
1. Kapı ağı FPGA'da CartPole'u kapalı döngüde Python referansıyla aynı ödülle oynuyor (100 bölüm, 47.682 adım, her
   adımda FPGA = ARM). Python'dan tek fark, 100 bölümün 1'inde 448. adımdan sonra libm kaynaklı yörünge ayrılması; newlib cos/sin ile
   Python'da yeniden oynayınca kartın 400 son durumunun hepsi birebir çıktı.
2. Bu ağda (2x128 t8, 245 kapı) FPGA, aynı ağı aynı termometreyle koşan ARM'dan adım başına yalnızca %3.1 hızlı (1404.8 / 1362.4);
   karar kısmında %5 (831 ve 873 ns). Ağ, H4'ün kesişim noktasında (CartPole ~230 kapı) ve kapalı döngü bunu doğruluyor.
3. **Ölçüldü:** Yeten en küçük kapı ağı (2x32 t3, 5 tohumda test 0.9995) ARM'da adımı 933.4 ns'ye indiriyor. Bu,
   FPGA döngüsünden (1362.4) 1.46 kat hızlı; karar kısmında 2.07 kat (402 ve 831 ns). Önceki tahmin (981 ns, 1.39 kat)
   ARM aleyhine tutucuydu.
4. **H3 kapalı döngüde:** doğrusal float politika adımı 621.0 ns (FPGA döngüsünden 2.19 kat hızlı, karar 89.6 ns,
   9.3 kat), 4 bit doğrusal 825.9 ns (1.65 kat, karar 294.5 ns). İkisi de her bölümde 500 aldı.
5. Döngünün %39'u fizik ve gözlem (531.4 / 1362.4). Bu yüzden karar ne kadar hızlanırsa hızlansın adım 531 ns'nin
   altına inmiyor; en hızlı politikayla (float doğrusal) bile döngü FPGA döngüsünün 0.46'sı.
6. Gerçek zaman: CartPole'un adımı 20 ms (50 Hz). 1.36 µs'lik döngü bundan yaklaşık 14.700 kat kısa; bu görevde gecikme
   farkının pratik etkisi yok. Fark ancak kHz düzeyinde ya da daha hızlı kontrol döngülerinde veya bir periyotta çok
   sayıda karar gerektiğinde önem kazanır.
7. Sözleşme termometresiyle ARM döngüsü 1991.7 ns, yani FPGA döngüsünden 1.46 kat yavaş. Bu fark ağdan değil
   termometreden geliyor (sürüm 1'deki görünür "FPGA önde" sonucu bu yüzden yanıltıcıydı).
