# Pendubot demo: kart kaydı (2026-11-30)

Program `sw/pb_demo.c` (+ `sw/pb_demo_fizik.h`, veri `gen/out/pbdemo/pb_demo_data.h`), platform arty_pbk2 (dünkü 64x32
çekirdek bitstream'i), Vitis uygulaması pbdemo, `-O2`, kütüphane `m`. Kayıt `results/pbdemo_2026-11-30.txt`
(3.578 satır, 708 E + 2.832 F satırı, okuyucu `gen/pb_demo_oku.py` checksum'larla 0 hata). Demo sayfası:
`demo/pendubot/index.html` (+ `veri.json`,
`analysis/pb_demo_sayfa.py` ile üretildi).

Sol: gürbüz 8 bit 64 s0, ARM NEON. Sağ: gürbüz 8 bit 64x32 s0, FPGA çekirdeği (pb_6432_v @0x43C00000). Fizik iki
tarafta da kartın ARM çekirdeğinde (yarışmanın dayanıklılık benzetimi: dt 0,002, 10 s, 100 Hz kontrol). 144 tek itme
(sıra önceden sabit, tohum 20261129) + yarışmanın 210 model bölümü.

## Beklenti (96da344, koşudan önce) ve sonuç

| | Beklenti | Kart | |
|---|---|---|---|
| Doğruluk | DOGRULUK GECTI, çapraz 0, zaman aşımı 0 | altın 64x32 400 + 64 200: 0 hata; çapraz 0/0, zaman aşımı 0, en çok 8 okuma | **tuttu** |
| İtme, 10. s ayakta: 64 | 96-112 | 100 / 144 | **tuttu** |
| İtme: 64x32 | 110-126 | 120 / 144 | **tuttu** |
| Model, 10. s ayakta: 64 | 94-110 | 99 / 210 | **tuttu** |
| Model: 64x32 | 112-127 | 116 / 210 | **tuttu** |
| Karar, NEON 64 | 2,0-2,3 µs | 2,136 µs | **tuttu** |
| Karar, FPGA 64x32 | 2,2-2,4 µs | 2,281 µs | **tuttu** |
| Karar, NEON 64x32 | 3,8-4,1 µs | 3,939 µs | **tuttu** |

Skaler C: 64 10,69 µs, 64x32 22,50 µs. Süreler 29 Kasım ölçümleriyle aynı (NEON 64 2,108, FPGA 64x32 2,281,
NEON 64x32 3,944 µs).

## Bilgisayarla ve bulut beklentisiyle karşılaştırma (`analysis/pb_demo_karsilastir.py`, `results/pbdemo_karsilastirma.txt`)

- Aynı C, x86 glibc'de: 708 koşunun hiçbirinde son durum bit bit aynı değil, başarı 514/708'de aynı. Kare kodları
  (12 bit) çoğunlukla ~4. saniyede ayrışıyor (medyan 3,96 s, en erken 2,36 s). qemu-arm glibc ile de aynı tablo
  (534/708). x86 ile qemu-arm arasında bile 387/708 bit bit aynı. Neden: kartın libm'i (newlib) sin/cos/atan/exp'in
  son bitinde glibc'den farklı; sistem kaotik. Karar yolu farkı değil: kartta her NEON ve FPGA kararı skaler C ile
  aynı (çapraz 0).
- Bulutun 16 ölçümlü beklentisiyle (toplam başarı, Bernoulli std): itme 64 100 vs 104,4 ± 5,1 (z −0,86), 64x32 120 vs
  117,7 ± 4,4 (z +0,52); model 64 99 vs 101,8 ± 5,2 (z −0,54), 64x32 116 vs 119,4 ± 4,4 (z −0,76). Kartın sayıları
  bulutun dağılımının içinde.
- 16 ölçümde kesin olan senaryolar kartta da büyük ölçüde aynı: kesin başarısız 109 model koşusunun 108'i, kesin
  başarılı 31 koşunun 28'i kartta da aynı sonuçta.
- Kartta itme: yalnız 64x32 ayakta 38, yalnız 64 ayakta 18, ikisi 82, hiçbiri 6. Model: 37 / 20 / 79 / 74.

## Okuma

Demo, bulutta öngörülen farkı kartın kendi koşusunda gösteriyor: 64x32 iki kümede de önde (64x32 / 64: itme %83 / %69, model
%55 / %47). Tek tek bölümler kaotik olduğu için sayfa sonucu oran olarak sunuyor, itme sırası sonuca bakılmadan
sabitlendi. FPGA kararı değiştirmiyor; katkısı 64x32'yi 64'ün NEON süresine yakın (2,28 / 2,14 µs) çalıştırması.
