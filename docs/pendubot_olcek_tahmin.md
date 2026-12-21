# Pendubot giriş ölçeği düzeltmesi: ön tahmin (2026-11-26, koşudan önce)

Koşu: train/pendubot_olcek.sh (iki tork, 5 tohum, hepsi `--olcek max`). Sonuç docs/pendubot_sonuc.md'ye yazılacak,
bu dosya değiştirilmeyecek.

## Dayanak
- Hassasiyet koşusu (52968d6): 8 bit kaybı bit sayısından değil, girişin ±4 std'de kırpılmasından. 12 ve 16 bit de aynı
  [-4, 4) aralığında olduğu için yardım etmedi. Float öğrenciye yalnızca kırpma eklenince 10 Nm'de 0,99'dan 0,02-0,53'e
  düşüyor; yalnızca 1/32 yuvarlama eklenince 0,99'da kalıyor (docs/pendubot_sonuc.md, "Giriş aralığı").
- Bulutta, 6 Nm deneme ustasıyla (GPU makinesindekinden farklı usta), tohum 0, tek koşu:

| Ağ | std ölçek (eski) | max ölçek (yeni) |
|---|---|---|
| 32x32, 8 bit | 0,82 | 0,96 |
| 64, 8 bit | - | 0,81 |
| 16, 8 bit | - | 0,42 |
| 16, ağırlık float, giriş 8 bit | 0,40 | 0,84 |
| 16, ağırlık 8 bit, giriş float | 0,69 | 0,54 |

## Tahminler
1. 10 Nm'de en az bir 8 bit MLP yapılandırması (32x32 ya da 64x64) 5/5 geçer. Önceki koşuda hiçbiri geçmemişti
   (en iyisi 64x64, ortalama 0,59).
2. 6 Nm'de 32x32 8 bit ortalaması std ölçekteki 0,902'nin üstüne çıkar ve 5/5 geçer.
3. Tek gizli katmanlı 16 nöron 8 bit iki torkta da 5/5 geçmez. Bulutta yalnızca ağırlıklar 8 bit olunca bile 0,54-0,69
   kaldı, yani küçük ağda ağırlık nicemlemesi de kayıp yaratıyor.
4. Doğrusal politika iki torkta da 0/5 kalır (ölçek kapasite eksikliğini gidermez).
5. Ağırlıkları float, girişi 8 bit olan 16 nöron, max ölçekle iki torkta da ortalama 0,75'in üstünde olur.

Karar kuralı: 1 ve 2 tutarsa raporda "Pendubot'ta 8 bit yetiyor; deneme koşusundaki kayıp giriş ölçeği hatasıydı,
hassasiyet sınırı değil" yazılır. 1 tutmazsa 10 Nm'de ölçekten başka bir kayıp kaynağı daha var demektir.
