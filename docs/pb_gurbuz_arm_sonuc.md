# Gürbüz Pendubot ağları kartta, yalnızca ARM: sonuç (2026-11-29, Türkiye saatiyle ~13:25)

Beklenti koşudan önce 8992a7c'nin commit mesajına yazıldı (NEON modeli 822 ns + 1,07 ns/MAC, 6 ölçülmüş ağdan).
- Program `sw/pb_arm.c` (dünkü ARM-only koşusuyla aynı), veri `gen/out/pbg` (8 ağ, `pendubot_t6r` s0). Platform
  arty_ps (bitstream yok), uygulama pbg_arm, -O2, `m` kitaplığı bağlı.
- Ham seri çıktı `results/pbg_arm_2026-11-29.txt`. Süreler 100'lük grupların medyanı / 100.

## Özet

- 8 ağın hepsi doğru: her ağda 200 altın vektörde skaler ve NEON 0 hata, 10.240 rastgele gözlemde NEON = skaler.
- 4 NEON tahmininin 4'ü tuttu. 64x32 NEON kararı 3.937 ns.
- Kapalı döngü (bozulmasız ortam, 100 test bölümü): 64, 128 ve float 64 100/100 başarı. 64x32 kartta 99/100, Python'da
  100/100. Fark tek bölüm (tohum 20026): kartta düşüyor, Python'da kalkıyor.
- 64x32 FPGA çekirdeği için beklenen karar 1.441 + 810 ≈ 2.250 ns. Bu, NEON'dan yaklaşık 1,75 kat hızlı demek (64'te 1,46).

## Karar süreleri (ns)

| Ağ | MAC | Skaler | NEON | Beklenti (NEON) | Sonuç |
|---|---|---|---|---|---|
| 64 b8 | 960 | 10.694 | 2.136 | | |
| 96 b8 | 1.440 | 15.679 | 2.848 | 2.300-3.000 | TUTTU |
| 32x32 b8 | 1.504 | 13.105 | 2.501 | | |
| 128 b8 | 1.920 | 20.662 | 3.506 | 2.800-3.700 | TUTTU |
| 64x32 b8 | 2.720 | 22.468 | 3.937 | 3.500-4.600 | TUTTU |
| 48x48 b8 | 3.024 | 23.950 | 4.203 | 3.800-5.000 | TUTTU |
| 64x64 b8 | 5.056 | 37.993 | 6.618 | | |
| 64 float | 960 | 10.542 | 4.044 | | |

- Aynı boyuttaki ağlarda süreler dünkü nominal ağlarla neredeyse aynı (64 b8 NEON 2.136 / 2.105, 32x32 2.501 / 2.501, 64x64
  6.618 / 6.617). Süre ağırlıkların değerine değil boyutuna bağlı, beklendiği gibi.
- NEON modeli (822 + 1,07 × MAC) tek gizli katmanı geniş ağlarda az tahmin ediyor: 128'de model 2.876, ölçülen 3.506
  (%22 fazla); 96'da 2.363 / 2.848. İki gizli katmanlı ağlarda yakın: 64x32 3.732 / 3.937, 48x48 4.058 / 4.203.
- 6 girdili ilk katman geniş olunca giriş hazırlığı ve ReLU/kaydırma işleri nöron sayısıyla büyüyor; model bunları MAC
  sayısına bağlıyor. Bu bir tahmin, ayrıca ölçülmedi.

## Kapalı döngü ve fizik

| Politika | Ort. ödül kart | Ort. ödül Python | Başarı kart | Başarı Python | Döngü adımı skaler | NEON |
|---|---|---|---|---|---|---|
| 64x32 b8 | 873,96 | 874,44 | 99 | 100 | 29,35 µs | 10,79 µs |
| 64 b8 | 846,96 | 847,99 | 100 | 100 | 18,49 µs | |
| 128 b8 | 861,30 | 861,51 | 100 | 100 | 27,55 µs | |
| 64 float | 878,33 | 878,31 | 100 | 100 | 17,44 µs | |

- NEON döngüsü 64x32'de skalerle bit bit aynı (ödüller ve başarı aynı).
- Hiçbir bölüm Python'la birebir değil. 64x32'de eylem dizisinin Python'dan ilk ayrıldığı adım en erken 307. Sebep dünkü
  gibi kartın newlib cos/sin'i: 500 RK4 adımının 489'u Python'la birebir, en büyük göreli fark 2,9e-15.
- 64x32'nin 20026 bölümü tek başına düşüyor. Dünkü puan gürültüsü bulgusuyla (`docs/pendubot_sonuc.md`) aynı olay:
  politika tepede salınırken 1e-15 mertebesinde bir fark 10 saniye sonundaki sonucu çevirebiliyor.
- RK4 adımı bu koşuda 6.168 ns, dün 6.853 ns. Kod aynı (`pb_fizik.h`), yalnızca ölçülen 500 durum farklı (gürbüz ortamın
  test durumları). newlib sin/cos süresinin açıya bağlı olması en olası sebep; ayrıca denenmedi.

## Ne anlama geliyor

- Gecikme-dayanıklılık grafiğinin ARM ekseni artık tam: 8 gürbüz ağın hepsinin NEON süresi kartta ölçüldü.
- Dayanıklılık eşiğini (0,659) geçen iki 8 bit ağ 64x32 (0,678) ve 64x64 (0,684). NEON'da 3,94 ve 6,62 µs sürüyorlar,
  yani 64'ün 1,8-3,1 katı. Gürbüzlük için gereken ağ büyüdükçe FPGA'nın payı artıyor; 64x32 çekirdeğinin kart koşusu bunu
  sınayacak.
