# Pendubot: gürbüz eğitim 500 Hz'de (C seçeneği), ön tahmin

Yazıldığı an: 2026-11-27 ~10:10 UTC, GPU makinesi koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuç
`docs/pendubot_sonuc.md` içinde.

## Soru

100 Hz'de gürbüz eğitilen politikalar 500 Hz'de çöküyor. Usta 0,759'dan 0,451'e düşüyor. Tanıya göre sebep şu:
politika eğitimdeki ölçüm gecikmesini (0-40 ms) ve 10 ms'lik tutmayı telafi etmek için eylemi öne alıyor. 500 Hz'de
ölçüme 8 ms gecikme eklenince usta 0,749'a dönüyor (docs/pendubot_sonuc.md, 500 Hz tanısı).

Aynı bozulmalı ortamda doğrudan 500 Hz'de eğitilirse:
- Hızlı karar dayanıklılığı artırıyor mu?
- Gürbüzlük için gereken 8 bit ağ küçülüyor mu?

Bu ikinci soru, kartta ARM ile FPGA'nın yarıştığı ağ boyutunu belirliyor.

## Deney (train/pendubot_500.sh)

- **Ortam:** `PendubotT6R5-v0` (train/pendubot_dr.py, `PendubotDR500`). Bozulmalı ortamın aynısı, saniye cinsinden
  aynı bozulmalar. Tek fark: her eylem 1 RK4 alt adımı (2 ms), bölüm 5000 karar, ödül × 1/5. 100 Hz ortamı
  değişmedi; 6 bölümde 5619 adım eskisiyle bit bit aynı (bulut denetimi).
- **Usta:** 100 Hz gürbüz ustadan devam, 40M adım (80.000 s benzetim). Ufuk saniye cinsinden aynı kalsın diye
  gamma 0,995 → 0,999 (0,995^(1/5)), n_steps 256 → 1280. VecNormalize nominal ustanın istatistiklerinde donuk.
- **Öğrenciler:** 8 bit 64, 64x32, 64x64 (`--olcek max`) ve float 64. Her biri 5 tohum, aynı DAgger ayarları.
- **Test:** yarışma dayanıklılık testi 500 ve 100 Hz'de. 100 Hz'de eğitilenlerle yan yana:
  results/pendubot_500_ozet.txt.

Karşılaştırma değerleri (100 Hz'de gürbüz eğitim, 500 Hz testi): usta 0,451, 8 bit 64 0,140, 64x32 0,319,
64x64 0,312, float 64 0,224. Aynı ağlar 100 Hz testinde: 0,759, 0,466, 0,677, 0,691, 0,736.

## Tahminler

- **C1.** 500 Hz'de eğitilen usta, 500 Hz testinde 100 Hz'de eğitilen ustanın 100 Hz puanını (0,759) geçer.
  Aralık 0,76-0,88.
- **C2.** 500 Hz'de eğitilen usta, 100 Hz testinde kendi 500 Hz puanından en az 0,10 düşük (ters uyumsuzluk).
- **C3.** 500 Hz testinde her öğrenci türü, 100 Hz'de eğitilen karşılığından en az 0,20 yüksek.
- **C4.** 500 Hz'de 8 bit 64x32, gürbüzlük eşiğini (0,659) geçer ve nominal bölümde 5/5 başarılı.
- **C5.** 500 Hz'de 8 bit 64 eşiğin altında kalır (< 0,659). Yani hızlı karar 8 bit 64'ü gürbüz yapmaya yetmez.
- **C6.** 500 Hz ustada gecikme ölçütü, 100 Hz ustanınkinden (0,619) yüksek.

Not: Tahminler zayıf sezgiye dayanıyor, özellikle C1. 500 Hz'de PPO'nun 40M adımda yakınsayıp yakınsamayacağı
bilinmiyor. Usta yakınsamazsa (C1 çok düşük çıkarsa) bu yöntemin değil eğitim bütçesinin sınırı olarak raporlanır.
