# NEON taban çizgisi: ön kayıtlı tahmin (2026-11-23, kart koşusundan önce)

Bu dosya kart koşusundan önce yazıldı ve koşudan sonra değiştirilmeyecek. Sonuçlar docs/neon_sonuc.md'ye yazılacak.

## Soru
Şimdiye kadarki ARM sayıları düz C idi (vfpv3, NEON yok). Bir hakem "ARM tarafı eniyilenmemiş" diyebilir. Bu koşu, ARM'ın
eniyilenebilen iki kısmını NEON ile yeniden ölçüyor ve sonuçların yönünün değişip değişmediğine bakıyor:
1. **Termometre:** sayım termometresinin NEON hâli. Kapı ağı kararında hem FPGA yolu hem ARM yolu bunu kullanıyor.
2. **Klasik ağlar:** 16 ağın NEON hâli (doğrusal ve MLP, 4/8 bit tamsayı ve float32).

Kapı ağının kendisi NEON'a uygun değil. Her kapının iki girişi ağdaki rastgele iki kapıdan geliyor, NEON'da toplama
(gather) komutu yok; tek gözlemlik gecikmede bitleri tek tek toplamak gerekiyor. Derlenmiş skaler kod
(arm-linux-gnueabihf-gcc 13.3, -O2, cortex-a9) kapı başına 2.35-3.19 komut çalıştırıyor. Kartta ölçülen 2.68-3.2 ns/kapı,
650 MHz'te kapı başına 1.7-2.1 çevrim, yani saat başına 1.4-1.6 komut ediyor. Cortex-A9 en çok 2 komut işleyebildiği için
skaler kod sınıra yakın. Bu yüzden kapı ağı ARM süreleri bu koşuda değişmiyor.

## Kurulum
- Program sw/neon_arm.c, platform arty_ps (bitstream yok, PL'ye dokunulmuyor), -O2, -ffast-math yok.
- NEON kodu ayrı dosyalarda (sw/thermo_neon.c, gen/out/neon/kN_neon.c). Her dosya `#pragma GCC target("fpu=neon")` ile
  derleniyor, programın geri kalanı vfpv3 kalıyor. Böylece skaler sürümler eski ölçümlerle aynı derleniyor.
- Doğruluk bilgisayarda doğrulandı (gen/check_neon.py, qemu-arm -cpu cortex-a9, kartla aynı derleyici bayrakları):
  - termometre: 3 görev x 200.000 zorlayıcı gözlemde NEON = tamsayı termometresi ve NEON = sözleşme termometresi, 0 fark;
  - klasik ağlar: 16 ağın hepsinde 200 altın gözlemde 0 hata, 100.000 rastgele gözlemde NEON = skaler, 0 fark;
  - negatif deneme: termometrede `>` yerine `>=`, MLP'de yuvarlamalı kaydırma yerine düz kaydırma yapınca denetim KALDI.
- Bit eşitliği nasıl korunuyor:
  - termometre tamsayı anahtarlarla karşılaştırıyor;
  - (x - mu) / sd skaler VFP'de hesaplanıyor (NEON'da bölme yok);
  - tamsayı MAC'ler tam;
  - float katmanlarda her çıkışın toplama sırası skalerle aynı. NEON'un VMLA'sı birleşik değil, yani VFP ile aynı yuvarlıyor.
  - Tek bilinen fark NEON'un denormalleri sıfırlaması. Kartta da denetleniyor.

## Tahminler (ns, 650 MHz)

### Doğruluk
- Kartta da her şey GEÇER: termometrede 0 fark, 16 ağda altın gözlemlerde 0 hata, rastgele gözlemlerde NEON = skaler.

### Tekrar
- Aynı programdaki skaler süreler eski ölçümlerin %5'i içinde çıkar:
  - satır içi sayım termometresi 283.0 / 408 / 471.0 (termo_sonuc, m3_sonuc);
  - skaler klasik ağlar results/klasik_arm_2026-11-20.csv.

### Termometre (NEON, çağrı)
| Görev | D | Sayım (önceki) | NEON tahmini |
|---|---|---|---|
| CartPole | 4 | 283.0 | 120-250 |
| Acrobot | 6 | 408 | 180-350 |
| LunarLander | 8 | 471.0 | 180-350 |

Yapısal tahmin: D=6 ve D=8 aynı sayıda NEON vektörü kullanıyor (iki vektör), bu yüzden ikisinin süresi birbirinin %15'i
içinde çıkar.

### Klasik ağlar (NEON, gözlemden eyleme)
| Görev | Ağ | Skaler (2026-11-20) | NEON tahmini |
|---|---|---|---|
| CartPole | lin b4 / b8 | 331 / 334 | 150-300 |
| CartPole | lin float | 124 | 90-250 (kazanç beklenmiyor; NEON/skaler oranı 0.7-1.6) |
| CartPole | 16 b8 (96 MAC) | 1298 | 250-600 |
| CartPole | 16x16 b8 (352 MAC) | 3203 | 400-1000 |
| Acrobot | lin b4 / b8 | 647 / 648 | 200-400 |
| Acrobot | lin float | 458 | 200-400 |
| Acrobot | 16 b8 (144 MAC) | 2311 | 300-700 |
| Acrobot | 16x16 b8 (400 MAC) | 4283 | 450-1100 |
| LunarLander | lin b4 / b8 | 894 / 887 | 220-450 |
| LunarLander | lin float | 652 | 220-450 |
| LunarLander | 32 b8 (384 MAC) | 3700 | 450-1100 |
| LunarLander | 64x64 b8 (4864 MAC) | 34069 | 3000-8000 |
| LunarLander | 64x64 float (4864 MAC) | 41333 | 5000-12000 |

- NEON tamsayı MAC eğimi 0.6-1.6 ns/MAC (skaler 6.8-7.7).
- Kural (yön): tamsayı doğrusal ve bütün MLP'lerde NEON skalerden hızlı. Kazanç D ve MAC sayısıyla büyüyor.

### Sonuçlara etkisi
- **H3 yönü değişmez, güçlenir.** Doğrusal politika ARM'da, aynı görevin kapı ağı FPGA gidiş-dönüşünün (631 / 841 / 1051)
  altında kalır. NEON'lu 4 bit doğrusal politika CartPole'da AXI-Lite'ın mutlak alt sınırının (yaklaşık 393 ns, tek
  yazma + tek okuma) altına iner. Acrobot ve LunarLander'da bu sınıra yakın kalır (tahmin aralıkları 200-400 ve
  220-450).
- **H4 yönü değişmez.** Kapı ağı kararında termometre iki yolda da aynı oranda kısalır. Büyük ağlarda FPGA'nın ARM'a
  üstünlüğü biraz artar, küçük ağlarda ARM'ın üstünlüğü kalır. Örnek, LunarLander 2x256 t8 karar oranı sayım
  termometresiyle 1.31x idi (M3). M3'ün ağ süreleri (ARM 1512, FPGA 1050.6) ve NEON termometresinin tahmin aralığıyla
  1.33-1.38x çıkıyor. Bu bir hesap; bu koşuda FPGA ölçülmüyor.
