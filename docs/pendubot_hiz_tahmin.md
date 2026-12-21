# Pendubot kontrol hızı tanısı: ön tahmin

Yazıldığı an: 2026-11-27 ~09:00 UTC, GPU makinesi koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuç
`docs/pendubot_sonuc.md` içinde.

## Soru

Gürbüz (bozulmalı ortamda) eğitilen politikalar 500 Hz'de çöküyor. Usta 100 Hz'de 0,759, 500 Hz'de 0,451. 8 bit 64 ise
0,466'dan 0,140'a düşüyor. Öğrencilerin çoğu 500 Hz'de bozulmasız x0 = 0 bölümünü bile tamamlayamıyor. Nominal
eğitilenler ise 500 Hz'de iyileşiyordu. Neden?

## Deney (train/pendubot_hiz.py)

Benzetim, dayanıklılık testinin kendisi (train/pendubot_saglam.py). Betik önce `k = 5` ve `k = 1`'in eski testle bit bit
aynı olduğunu denetliyor. Bulutta 722 bölümde geçti.

- **E1, hız taraması:** Denetleyici her k benzetim adımında (2 ms) bir çağrılıyor: 100, 125, 167, 250, 500 Hz. Usta,
  float 64 ve 8 bit 64x64, nominal ve gürbüz eğitim. Öğrencilerde 5 tohum.
- **E2, 500 Hz'de müdahale:**
  - Ölçüme ek gecikme: 4 ve 8 ms. Politika yavaş döngüye göre ayarlanmışsa bu toparlar.
  - Motora son 5 komutun ortalaması: 100 Hz'deki tutmanın yumuşatmasını taklit eder. Sorun hızlı eylem değişimiyse
    bu toparlar.
- **E3, davranış:** Bozulmasız bölümde 100 ve 500 Hz'de şunlara bakılıyor: başarı, tepeye ilk varış, son 5 s'de tepede
  geçen oran, saniyede eylem değişimi, ortalama |eylem farkı|, uç eylem (0 ya da 8) oranı.

## Tahminler

- **H1.** Gürbüz eğitilen üç politika türünde (usta, float 64, 8 bit 64x64) genel puan hız arttıkça düşüyor: 100 →
  500 Hz boyunca hiç artmıyor. Üçünde de 250 Hz'deki puan, 100 Hz'dekinin en az 0,10 altında.
- **H2.** Nominal eğitilenlerde her hızdaki puan, 100 Hz'dekinden en çok 0,10 farklı.
- **H3.** 500 Hz'de bozulmasız bölümde başarısız olan gürbüz politikaların en az üçte ikisi tepeye en az bir kez
  varıyor. Yani çöküş dengede tutma evresinde.
- **H4.** 100 Hz'de gürbüz politikalar eylemini nominal olanlardan sık değiştiriyor: aynı türde saniyedeki değişim en az
  1,5 kat.
- **H5.** 500 Hz'de 5 komut ortalaması gürbüz ustayı ≥ 0,605'e (kaybın yarısı) geri getiriyor. 8 ms ek gecikme
  getirmiyor (< 0,605).

Not: Bu tahminler zayıf bir sezgiye dayanıyor. Asıl amaç sebebi ayırmak.
