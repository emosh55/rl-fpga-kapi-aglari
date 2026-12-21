# Pendubot: gürbüz eğitim 500 Hz, 2. deneme, ön tahmin

Yazıldığı an: 2026-11-27 ~13:45 UTC, GPU makinesi koşusundan ÖNCE. Koşudan önce bir kez düzeltildi (~14:50 UTC, aşağıda
"Koşudan önce düzeltme"); ilk hâli c4b5554'te. Bundan sonra değiştirilmez; sonuç `docs/pendubot_sonuc.md` içinde.
1. deneme ve tahminleri: docs/pendubot_500_tahmin.md; sonuçları results/pendubot_500_ilk/.

## Neden 2. deneme

1. denemede usta ilk 2M adımda çöktü: ortalama bölüm ödülü 720'den 361'e düştü ve toparlanmadı. Sıcak başlangıçta
gamma (0,995 → 0,999), n_steps (256 → 1280) ve ödül ölçeği (× 1/5) birlikte değişmişti. Değer ağı eski ufka göre
eğitilmişti; ilk güncellemelerde avantajlar yanlış hesaplanınca politika bozulmuş olabilir.

## Değişiklik (yalnızca usta eğitimi; ortam, öğrenciler ve test aynı)

- **Isınma:** ilk 2M adımda politika donuk, yalnızca değer ağı öğreniyor (bulutta denetlendi: ısınmada politika
  ağırlıkları değişmiyor, değer ağı değişiyor).
- **Sonra:** öğrenme hızı 3e-4 → 1e-4, clip 0,2 → 0,1, target_kl 0,02. Ardından 40M adım.
- **Durma kuralı:** ısınmadan sonraki 5M adımda son 100 bölümün ortalama ödülü < 600 ise eğitim durur, öğrenci
  eğitilmez, sonuç negatif raporlanır.

## Koşudan önce düzeltme (~14:50 UTC)

Koşudan önceki gözden geçirmede 1. denemenin ayarlarında iki açık daha bulundu:

1. **Güncelleme başına gradyan adımı 5 katına çıkmıştı.** n_steps 1280'e çıkarken batch_size 256'da kalmıştı. Böylece
   güncelleme başına 80 × 10 = 800 gradyan adımı atılıyordu; 100 Hz eğitimde bu sayı 16 × 10 = 160. lr 3e-4 ve clip
   0,2 ile politika her güncellemede 100 Hz eğitimdekinin kabaca 5 katı değişebiliyordu. Bu, çöküşün ikinci olası
   nedeni. Düzeltme: batch_size 1280, yani güncelleme başına yine 160 gradyan adımı.
2. **GAE lambda 0,95'te kalmıştı.** 500 Hz'de bu, avantaj tahmininin zaman sabitini 200 ms'den 40 ms'ye indirir ve
   tahmin değer ağına daha çok yaslanır. Düzeltme: 0,95^(1/5) ≈ 0,990.

Bu iki düzeltmeyle gamma, GAE lambda, n_steps ve batch_size saniye cinsinden 100 Hz eğitimle aynı.

Ek olarak:

3. **İki öğrenme hızı paralel.** Karar aralığı küçülünce tek bir eylemin avantajı da küçülür ve sinyal/gürültü oranı
   düşer (Tallec, Blier, Ollivier, ICML 2019, arXiv 1901.09732; Park vd., NeurIPS 2021, arXiv 2111.03941). 1e-4 çöküşe
   karşı daha güvenli ama 40M adımda yetersiz kalabilir; 3e-4 100 Hz eğitimle aynı. İkisi aynı anda koşar. Isınma,
   clip 0,1, target_kl 0,02 ve durma kuralı ikisinde de aynı.
4. **Doğrulama ve seçim.** Isınma sonunda ve her 2,5M adımda belirlenimci politika 20 sabit bozulmalı bölümde ölçülür
   (tohum 30000-30019; eğitim, durum toplama, DAgger, seçim ve test tohumlarından ayrı). Her varyantta en iyi doğrulama
   puanlı ağırlıklar usta olur. Durma kuralına takılmayan varyantlardan doğrulama puanı yüksek olan seçilir
   (train/pendubot_500_sec.py). Test tohumları (20000-20099) ve yarışma dayanıklılık testi seçimde kullanılmaz. Adım 0
   (100 Hz usta, değişmemiş) de aday; o seçilirse "500 Hz eğitimi doğrulamada iyileştirmedi" diye raporlanır.
5. **Günlük.** Her 100k adımda son güncellemenin açıklanan varyansı (ev), KL'si ve kırpma oranı yazılır. Isınmanın
   yetip yetmediği ev'den görülür.

## Tahminler

- **D1.** Isınma bitince (2M adım) ortalama ödül her varyantta hâlâ ≥ 650. Politika donuk olduğu için bu bir tahminden
  çok denetim.
- **D2.** Hiçbir varyantta durma kuralı tetiklenmez: ısınmadan 5M adım sonra ortalama ödül ≥ 600. (Düzeltmeden önce:
  "Durma kuralı tetiklenmez", tek varyant.)
- **D3.** Eğitim sonunda seçilen usta, 500 Hz testinde 100 Hz'de eğitilen ustanın 500 Hz puanını (0,451) geçer.
- **D4.** Seçilen usta 500 Hz testinde bozulmasız x0 = 0 bölümünü başarır.
- **D5.** 500 Hz testinde 8 bit 64x32, 100 Hz'de eğitilen karşılığından (0,319) yüksek.
- **D6.** (Düzeltmede eklendi.) Seçilen varyantta en iyi doğrulama adımı 0 değil, yani 500 Hz eğitimi doğrulamada 100 Hz
  ustayı geçer.

C1'deki iddialı hedef (100 Hz ustanın 0,759'unu geçmek) burada tahmin edilmiyor. D3 daha düşük bir eşik: 500 Hz'de
eğitimin, 100 Hz'de eğitilip 500 Hz'de kullanmaktan iyi olması.

Asıl çıta (tahmin değil, sonuçta yan yana yazılacak): 100 Hz usta, 500 Hz'de ölçüme 8 ms gecikme eklenince 0,749 alıyor
(docs/pendubot_sonuc.md, 500 Hz tanısı). 500 Hz'de eğitimin bu ucuz düzeltmeden iyi olup olmadığı ayrıca raporlanır.
