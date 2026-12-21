# Pendubot float 16 kartta, yalnızca ARM: sonuç

Koşu: 2026-12-03 Türkiye saatiyle ~00:25 (2026-12-02 21:25 UTC). Ön tahmin koşudan önce yazıldı ve değiştirilmedi:
`docs/pb_f16_tahmin.md` (a98ba78).

- Program `sw/pb_arm.c`, uygulama pbf16_arm, platform arty_ps (bitstream yok), -O2, `m` kitaplığı bağlı. Derleme
  uyarısız.
- Veri `gen/out/pbf16` (paket `sw/pb_f16.zip`, 21 dosya). Ham seri çıktı `results/pb_f16_2026-12-02.txt`.
- Süreler 100'lük grupların medyanı / 100.

## Özet

- Float 16 (240 MAC) NEON'da kararı **1.349,8 ns**'de veriyor. FPGA'daki 8 bit 64 çekirdeği 1.440,8 ns
  (`docs/pbk_sonuc.md`). ARM %6,3 hızlı, FPGA/ARM = 1,07. Önceden konan kurala göre (±%10) nominal Pendubot satırı
  **başa baş**: kazanan yazılmaz, iki süre yan yana verilir.
- Beş sayısal tahminin beşi tuttu (F1-F5). 0 hata, NEON kapalı döngüsü skalerle 100/100 bölümde aynı. Başarı 100/100,
  ortalama ödül Python'un %0,003 içinde.
- Döngü adımı da eşit: float 16 NEON 9,63 µs, FPGA (8 bit 64) 9,69 µs.
- Ek ölçüm (ön kayıtta yoktu, aşağıda): float 16'nın dayanıklılık puanı 8 tekrarlı ölçümde **0,681 ± 0,006**, eşik
  0,652'nin üstünde, 5 tohumun hepsi geçiyor. Yani float 16 dayanıklılık hedefini de karşılıyor. Bu hedefte ARM
  (float 16 NEON 1,35 µs) FPGA'nın 64x32 çekirdeğinden (2,28 µs) **1,69 kat hızlı**.

## Süreler (ns)

### Karar (gözlemden eyleme)

| Ağ | MAC | Skaler | NEON | Önceki ölçüm (skaler / NEON) |
|---|---|---|---|---|
| **float 16** | 240 | **3.007,7** | **1.349,8** | yeni |
| 8 bit 16 | 240 | 3.128,6 | 1.206,3 | 3.091,8 / 1.205,8 |
| 8 bit 64 | 960 | 10.676,4 | 2.106,7 | 10.719,8 / 2.105,1 (pbk koşusunda 10.783 / 2.108,0) |
| float 64 | 960 | 10.354,6 | 4.043,4 | 10.355,0 / 4.043,9 |

- Aynı boyutta float, 8 bitten biraz yavaş: 16'da NEON 1,12 kat, 64'te 1,92 kat. Küçük ağda sabit kısım baskın.
- Float NEON'un dörtlü vmla modeli (sabit ~704 ns + 11,6 ns/dörtlü) float 16 için 1.540 ns diyordu; ölçüm 1.350 ns.
  Üç float noktası (72, 288, 400 dörtlü: 1.350, 4.043, 5.339 ns) tam doğru üstünde değil; eğim küçük ağda daha dik,
  sabit kısım ~450 ns. Sebebi ölçülmedi.

### Fizik ve döngü

| Ölçüm | Süre |
|---|---|
| RK4 adımı | 6.738,1 |
| gözlem + ödül + yükseklik | 592,8 |
| döngü adımı, float 16 skaler | 11.183,7 |
| döngü adımı, float 16 NEON | 9.633,5 |
| döngü adımı, 8 bit 64 skaler | 18.823,8 |

- Karşılaştırma (farklı programlar): 8 bit 64 çekirdeğiyle FPGA döngüsü 9,69 µs, NEON 10,30 µs (`docs/pbk_sonuc.md`).
  Float 16 NEON döngüsü 9,63 µs. RK4 çıkarılınca FPGA 2,83 µs, float 16 NEON 2,90 µs (bu programda RK4 6,74 µs,
  pbk programında 6,86 µs). İkisi de %2 içinde: bütün adımda fark yok.

## Kapalı döngü (100 test bölümü, 1.000 adım)

| Politika | Yol | Ort. ödül kart | Python | Python'la birebir | Başarı kart / Python |
|---|---|---|---|---|---|
| float 16 | skaler | 850,5224 | 850,4996 | 0/100 | 100 / 100 |
| float 16 | NEON | 850,5224 | 850,4996 | 0/100 | 100 / 100 |
| 8 bit 64 | skaler | 842,7281 | 843,1574 | 0/100 | 99 / 99 |

- NEON ve skaler float 16 döngüleri 100 bölümün hepsinde bit bit aynı.
- Python'la hiçbir bölüm bit bit aynı değil; en erken ayrılma 359. adımda, en büyük bölüm ödülü farkı 2,7. Sebep
  önceki koşularla aynı: kartın newlib cos/sin'i Python'un glibc'sinden son bitte ayrılıyor (RK4 adımlarının 489/500'ü
  birebir, en büyük göreli fark 5,3e-15) ve kaotik sistem bunu büyütüyor. Başarı her bölümde aynı.

## Tahminle karşılaştırma

| Tahmin | Ölçüm | Sonuç |
|---|---|---|
| F1 doğruluk: 4 ağda 0 hata, NEON = skaler, NEON döngüsü 100/100 aynı | 0 hata, 10.240 rastgelede 0 fark, döngü 100/100 aynı | TUTTU |
| F2 float 16 NEON 1.100-2.300 ns | 1.349,8 | TUTTU (merkez 1.550'nin %13 altında) |
| F3 float 16 skaler 2.600-3.600 ns | 3.007,7 | TUTTU |
| F4 çapalar %5 içinde (NEON 1.206 / 2.105-2.136 / 4.044) | 1.206,3 / 2.106,7 / 4.043,4 | TUTTU |
| F5 başarı 97-100/100, ödül Python'un %1 içinde | 100/100, %0,003 | TUTTU |
| F6 1.441 ns'nin altında kalma olasılığı ~%40 | altında (1.349,8) | olasılık tahmini, puanlanmaz |
| Karar kuralı | 1.300-1.585 bandında | **başa baş** |

## Ek ölçüm: float 16 dayanıklılık hedefini de geçiyor mu

Ön kayıtta yoktu. Sonuç geldikten sonra sorulan soru: float 16 nominal satırda FPGA'yla başa başsa, dayanıklılık
hedefinde de rakip mi? Raporun dayanıklılık tablosunda (`docs/pendubot_sonuc.md`) float 16'nın puanı 0,678'di, ama bu
tek ölçümdü ve puan kaotik. Kural 8 tekrarlı ölçüm (train/pendubot_gurultu.py, m1 × (1 + j·1e-12), j = 0..7).

Komut (bulut, 2026-12-02 ~21:30 UTC, 2 dakika):
`python train/pendubot_gurultu.py --on pendubot_t6 --ag K-16_b0 K-64_b8_m --ayar 100 --cikti results/pendubot_gurultu_f16`
Özet `results/pendubot_gurultu_f16_ozet.txt`.

| Ağ (nominal eğitim, 100 Hz) | 5 tohum ort. (8 ölçüm) | Tohum ortalamaları | Eşik 0,652 |
|---|---|---|---|
| float 16 | **0,681 ± 0,006** | 0,671 / 0,704 / 0,692 / 0,670 / 0,667 | 5/5 geçiyor |
| 8 bit 64 | 0,652 ± 0,009 | 0,626 / 0,660 / 0,661 / 0,650 / 0,664 | sınırda (3/5) |

- Karşılaştırma için dayanıklılık eğitimli ağlar (aynı ölçüm, 9b1d74c): 8 bit 64x32 0,678, 8 bit 64x64 0,684,
  float 64 0,756. Eşik ustanın 8 ölçüm ortalamasının (0,752) 0,10 altı.
- Float 16, dayanıklılık için özel eğitilmediği halde 8 bit 64x32 kadar dayanıklı. 8 bitlik ağlar aynı dayanıklılığa
  ancak 64x32 (2.720 MAC) ile ulaşıyordu.

## Ne anlama geliyor

1. **Pendubot'ta FPGA, ARM'ın en ucuz yeterli politikasını geçmiyor.** Nominal hedefte float 16 NEON 1,35 µs, FPGA
   (8 bit 64 çekirdeği) 1,44 µs: başa baş. Dayanıklılık hedefinde float 16 NEON 1,35 µs, FPGA (8 bit 64x32 çekirdeği)
   2,28 µs: ARM 1,69 kat hızlı.
2. **FPGA'nın Pendubot'taki üstünlüğü yalnızca aynı 8 bit ağa karşı:** 64'te 1,46 kat, 64x32'de 1,73 kat. Bu ölçümler
   doğru, ama karar kuralı "ARM'ın en hızlı yeterli politikasıyla karşılaştır" diyor.
3. **Sebep nicemleme:** Pendubot'ta 8 bit ağ ölçütü ancak 64 nöronla (960 MAC) geçiyor, float ağ 16 nöronla (240 MAC)
   geçiyor. 8 bitin dört kat büyük ağ istemesi, FPGA çekirdeğinin kazancını siliyor. FPGA'nın tavanı (t_PL → 0,
   paketleme dahil) 1.190 ns; bu bile float 16 NEON'dan yalnızca 1,13 kat hızlı olurdu.
4. Açık soru: 8 bitten geniş sabit noktalı (12-16 bit) 16 nöronlu bir ağ Pendubot'u geçerse, DSP48 çekirdeği onu da
   taşıyabilir. Bu denenmedi.
