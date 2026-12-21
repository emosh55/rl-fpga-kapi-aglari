# Pendubot: gürbüzlük için en küçük 8 bit ağ, ön tahmin

Yazıldığı an: 2026-11-27 ~09:00 UTC, GPU makinesi koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuç
`docs/pendubot_sonuc.md` içinde.

## Soru

Gürbüz eğitimde:
- 8 bit 64 (960 MAC): genel 0,466, nominal ortamda 2/5 tohum başarılı.
- 8 bit 32x32 (1504 MAC): genel 0,593.
- 8 bit 64x64 (5056 MAC): genel 0,691, gürbüz ustanın (0,759) %91'i.
- Float 64: 0,736.

Gürbüzlüğü koruyan en küçük 8 bit ağ 960 ile 5056 MAC arasında nerede? Bu sınır, ARM'ın mı FPGA'nın mı kazandığını
belirliyor.

## Deney (train/pendubot_gurbuz_boyut.sh)

Aynı gürbüz usta ve aynı DAgger ayarları, `--olcek max`, 5 tohum. Yeni ağlar:

| Ağ | MAC |
|---|---|
| 96 | 1440 |
| 128 | 1920 |
| 64x32 | 2720 |
| 48x48 | 3024 |

Testler: yarışma dayanıklılık testi (100 ve 500 Hz, eski ağlarla birlikte) ve iki ortamda 100 test tohumu.

## Tahminler (100 Hz)

- **S1.** Tek katmanlı ağlarda genel puan genişlikle artıyor: 64 (0,466) < 96 < 128.
- **S2.** Yeni ağlardan en az biri (≤ 3024 MAC) 5 tohum ortalamasında genel ≥ 0,659 alıyor (gürbüz ustanın en çok 0,10
  altı). Aynı ağ nominal ortamda 5/5 tohumda 0,90'ı geçiyor.
- **S3.** 8 bit 128: genel 0,60-0,70.
- **S4.** İki katmanlı 48x48 (3024 MAC), tek katmanlı 128'den (1920 MAC) yüksek genel puan alıyor.
