# Pendubot kartta, yalnızca ARM: sonuç (2026-11-27, Türkiye saatiyle ~10:50)

Tahmin bu koşudan önce yazıldı ve değiştirilmedi: docs/pb_arm_tahmin.md (9a8fa38).
- Program sw/pb_arm.c, platform arty_ps (bitstream yok), -O2, `m` kitaplığı bağlı.
- Ham seri çıktı results/pb_arm_2026-11-27.txt.
- Süre ölçümü: 100'lük grupların medyanı / 100.

## Özet

- 8 Pendubot ağının hepsi kartta doğru çalıştı: altın vektörlerde skaler ve NEON 0 hata.
- 6 Nm Pendubot'u 8 bit 64 nöronlu ağ ARM'da kapalı döngüde 100 bölümün 99'unda kaldırıp tuttu. Ortalama ödül 842,73,
  Python'da 843,16.
- Karar süresi 64 b8: skaler 10,72 µs, NEON 2,11 µs. Bu, 100 Hz kontrol periyodunun %0,02'si.
- Ön tahmin: A1, A2, A5, A6, A7 tuttu. A3 kısmen tuttu, A4 tutmadı (aşağıda).

## Doğruluk

| Ağ | MAC | Altın 200: skaler / NEON hata | Rastgele 10.240: NEON ≠ skaler |
|---|---|---|---|
| lin b8 | 54 | 0 / 0 | 0 |
| 16 b8 | 240 | 0 / 0 | 0 |
| 32 b8 | 480 | 0 / 0 | 0 |
| 64 b8 | 960 | 0 / 0 | 0 |
| 32x32 b8 | 1504 | 0 / 0 | 0 |
| 64x64 b8 | 5056 | 0 / 0 | 0 |
| 64 float | 960 | 0 / 0 | 0 |
| 32x32 float | 1504 | 0 / 0 | 0 |

Fizik: 500 RK4 adımının 493'ü Python'la bit bit aynı. En büyük göreli fark 1,6e-15, yani yalnızca son bit.

## Kapalı döngü (100 test tohumu, 20000-20099, 1000 adım)

| Politika | Yol | Ort. R kart | Ort. R Python | Fark | Başarı kart | Başarı Python | Başarı aynı |
|---|---|---|---|---|---|---|---|
| 64 b8 | skaler | 842,73 | 843,16 | %0,05 | 99 | 99 | 100/100 |
| 64 b8 | NEON | 842,73 | 843,16 | %0,05 | 99 | 99 | 100/100 |
| 64 float | skaler | 871,82 | 871,76 | %0,01 | 100 | 100 | 100/100 |
| 32x32 b8 | skaler | 850,39 | 846,32 | %0,48 | 99 | 97 | 98/100 |
| lin b8 | skaler | 353,67 | 355,18 | %0,43 | 0 | 0 | 100/100 |

- NEON döngüsü skalerle 100/100 bölümde birebir aynı (ödül bit bit aynı). Bu beklenen sonuç: iki yol her gözlemde
  aynı eylemi veriyor.
- Hiçbir bölüm Python'la birebir aynı değil. 64 b8'de eylem dizisinin Python'dan ilk ayrıldığı adım en erken 354,
  çoğunlukla 400-500 arası.
- Sebep: kartın newlib sin/cos'u glibc'den son bitte ayrılıyor (500 adımın 7'sinde). Pendubot salınımı kaotik olduğu
  için bu fark birkaç yüz adımda büyüyüp bir eylemi değiştiriyor. Sonrasında yörünge farklı, ama başarı ve ortalama ödül
  aynı kalıyor. Yani karttaki sonuç Python'dakiyle istatistik olarak aynı, yörünge olarak değil.
- Karşılaştırma: qemu-arm'da (ARM glibc) 100 bölümün 85'i birebir aynıydı. newlib, ARM glibc'den daha sık ayrılıyor.

## Süreler (ns)

### Karar (gözlemden eyleme)

| Ağ | MAC | Skaler | NEON | NEON hızı |
|---|---|---|---|---|
| lin b8 | 54 | 1262,8 | 879,4 | 1,44x |
| 16 b8 | 240 | 3091,8 | 1205,8 | 2,56x |
| 32 b8 | 480 | 5700,6 | 1442,3 | 3,95x |
| 64 b8 | 960 | 10719,8 | 2105,1 | 5,09x |
| 32x32 b8 | 1504 | 13057,8 | 2501,0 | 5,22x |
| 64x64 b8 | 5056 | 37980,4 | 6617,0 | 5,74x |
| 64 float | 960 | 10355,0 | 4043,9 | 2,56x |
| 32x32 float | 1504 | 14187,9 | 5338,9 | 2,66x |

- Skaler süreye en küçük kareler ile uyan model: **240 ns sabit + çıkış nöronu başına 64 ns + MAC başına 5,7 ns**
  (6 ağ, en büyük artık 460 ns).
- Pendubot'un girişi 6 boyutlu, bu yüzden ilk katmanda her nöron yalnızca 6 MAC yapıyor. Nöron başına iş (yeniden
  ölçekleme, doyurma, ReLU) MAC'lardan daha pahalı. Ön tahmin bu nöron başına yükü hesaba katmamıştı (A4).
- 8 bit, skalerde float'tan hızlı değil (64: 10,72 / 10,36 µs). Cortex-A9'un VFP'si float'ı iyi çalıştırıyor.
  NEON'da ise 8 bit float'tan 1,9-2,1 kat hızlı.

### Fizik ve döngü

| Ölçüm | Süre |
|---|---|
| RK4 adımı (4 sağ taraf, sin/cos) | 6852,8 |
| Gözlem + ödül + yükseklik | 618,4 |
| Döngü adımı, 64 b8 skaler | 18877,3 |
| Döngü adımı, 64 b8 NEON | 10264,3 |
| Döngü adımı, 64 float skaler | 18552,8 |
| Döngü adımı, 32x32 b8 skaler | 21249,6 |
| Döngü adımı, lin b8 skaler | 9255,3 |

NEON'lu döngüde adımın %67'si RK4 (benzetim), %21'i karar. Gerçek bir robotta RK4 olmaz, ARM'ın işi yalnızca
gözlem ve karar olur.

## Ön tahminlerin değerlendirmesi

| | Tahmin | Ölçülen | Sonuç |
|---|---|---|---|
| A1 | 8 ağda skaler ve NEON 0 hata, NEON döngüsü 100/100 skalerle aynı | 0 hata, 100/100 | TUTTU |
| A2 | 500 fizik adımının ≥ 475'i birebir | 493 | TUTTU |
| A3a | Her politikada başarı ≥ 95/100 aynı, ort. R %1 içinde | 98-100 aynı, en çok %0,48 | TUTTU |
| A3b | 64 b8 kartta 97-100 başarılı, doğrusal 0 | 99 ve 0 | TUTTU |
| A3c | 64 b8 eylem dizisi birebir olan bölüm 20-95 | 0 (ilk ayrılma ≥ 354. adım) | TUTMADI |
| A4 | Skaler: 64 b8 6,5-8,5 µs; 64x64 b8 33-41 µs; doğrusal 0,3-0,8 µs | 10,72; 37,98; 1,26 µs | TUTMADI (64x64 tuttu, diğer ikisi yüksek) |
| A5 | NEON 64 b8 1,3-2,5 µs; ≥ 960 MAC'lı 8 bit ağlarda ≥ 3x | 2,11 µs; 5,1-5,7x | TUTTU |
| A6 | RK4 3-8 µs; gözlem vb. 0,6-2 µs; döngü skaler 8-20, NEON 5-14 µs | 6,85; 0,62; 18,88; 10,26 µs | TUTTU |
| A7 | NEON kararı 10 ms'nin %0,05'inden, 2 ms'nin %0,2'sinden az | %0,021 ve %0,105 | TUTTU |

- **A3c neden tutmadı:** Tahmin qemu-arm'daki ARM glibc sonucuna (85/100) dayanıyordu. Kartta newlib var ve onun
  sin/cos'u daha sık ayrılıyor. Başarıyı ve ödülü etkilemiyor (A3a, A3b tuttu).
- **A4 neden tutmadı:** Tahmin yalnızca MAC başına süreye (6,8-7,7 ns, LunarLander ağlarından) dayanıyordu. Pendubot ağları
  6 girişli. MAC'ı az, nöronu çok olan ağda nöron başına 64 ns yük baskın çıkıyor. MAC'ı çok olan 64x64'te tahmin
  tuttu.

## Ne anlama geliyor

- Zor görevde de ARM yeterince hızlı: 8 bit 64 ağın NEON kararı 2,1 µs. Dayanıklılık testinde uzmanın dayandığı gecikme
  16 ms mertebesinde. Bu görevde karar hızı kontrolün başarısını belirlemiyor.
- FPGA ile karşılaştırma için taban çizgisi bu: 64 b8 NEON 2,11 µs, skaler 10,72 µs. Sıradaki adımda aynı ağ hls4ml
  IP'si olarak FPGA'da ölçülecek (docs/pb_hls_tahmin.md, docs/pbk_tahmin.md).
