# Pendubot gürbüz eğitim: ön tahmin

Yazıldığı an: 2026-11-26, GPU makinesi koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuçlar `docs/pendubot_sonuc.md`
içinde bu maddelerle karşılaştırılır. Bulutta yalnızca küçük ölçekli bir boru hattı denemesi yapıldı (20k adım usta,
tek tohum, kısaltılmış DAgger); sayıları raporlanmaz.

## Ne yapılıyor

Nominal dayanıklılık testinde (`results/pendubot_saglam_ozet.txt`, 100 Hz) usta genel 0,708, 8 bit 64 nöron 0,639 aldı.
En zayıf ölçütler hız ölçüm gürültüsü (usta 0,29) ve gecikme (usta 0,43). Burada:

- Ortam `PendubotT6R-v0` (`train/pendubot_dr.py`): her bölümde altı bozulma grubunun her biri 0,4 olasılıkla etkin;
  değerler yarışma aralıklarından rastgele (model parametreleri, hız gürültüsü σ ≤ 0,5, tork gürültüsü σ ≤ 1,1,
  tepki r 0,1..2,0, gecikme ≤ 40 ms, darbe). Test ızgarası ve x0 = 0 eğitimde yok.
- Usta: nominal 6 Nm ustadan devam, 20M adım PPO, VecNormalize istatistikleri dondurulmuş.
- Öğrenciler: aynı ortamda DAgger, 8 bit `--olcek max` 64, 32x32, 64x64 ve float 64; 5 tohum.
- Test: aynı yarışma dayanıklılık testi (100 ve 500 Hz) ve iki ortamda 100 test tohumu.

## Tahminler (100 Hz)

- **G1.** Gürbüz ustanın genel puanı nominal ustanınkinden en az 0,05 yüksek (≥ 0,758).
- **G2.** Gürbüz ustada hız ölçüm gürültüsü puanı nominal ustadan yüksek (> 0,29).
- **G3.** Gürbüz usta nominal ortamda da iyi: nominal ustaya göre normalize test puanı ≥ 0,90.
- **G4.** Gürbüz 8 bit öğrenciler (64, 32x32, 64x64) tohum ortalaması genel puanda, nominal eğitilen aynı boyuttaki
  öğrenciden yüksek, ve gürbüz ustanın en çok 0,10 altında.
- **G5.** Gürbüz 8 bit 64 nöronlu öğrenci nominal ortamda 5 tohumdan en az 4'ünde 0,90'ı geçer.

Karşılaştırma için lider tablosu (robustness_v2, genel): AR-EAPO 0,913, EvolSAC 0,786, History SAC 0,770, TVLQR 0,767,
iLQR MPC 0,674, MC-PILCO 0,614.
