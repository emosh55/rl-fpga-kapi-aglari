# Pendubot 8 bit 64, elle yazılmış Verilog çekirdeği kartta: sonuç

Koşular: Vivado 2026-11-28 gece (Türkiye saatiyle ~01:00-01:50), kart 2026-11-29 ~13:17. Ön tahmin bu koşulardan
önce yazıldı ve değiştirilmedi: `docs/pbk_tahmin.md` (1ec05e0).

- Ağ `pendubot_t6_K-64_b8_m_s0` (6 → 64 → 9, 8 bit, 960 MAC). Çekirdek `hk_pb_64_v` + kabuk `axi_pbk_pb_64_v`,
  @0x43C00000, FCLK0 100 MHz. Vivado projesi C:/fpga/pbk (kaynak C:/fpga/pbv), platform arty_pbk, uygulama pbk64, -O2,
  `m` kitaplığı bağlı.
- Ham seri çıktı `results/pbk64_2026-11-29.txt`. Vivado sayıları `results/pbk64_vivado_2026-11-29.csv`.
- Süreler 100'lük grupların medyanı / 100 (pbk_test.c).

## Özet

- hls4ml'in hiçbir çeşidinin sığmadığı Pendubot ağı (en iyi zamanlamayı tutan hls4ml çeşidi 19.312 LUT, çip 17.600)
  elle yazılmış DSP çekirdeğiyle çipin %14'üne sığdı: bütün tasarım 2.530 LUT, çekirdek + kabuk 2.157 LUT, 80 DSP.
  80 DSP çipteki DSP'lerin tamamı.
- Kartta 400 altın vektör ve 10.240 rastgele gözlemde 0 hata. Kapalı döngüde 100 bölüm × 1.000 adımın hiçbirinde
  FPGA eylemi ARM'dan ayrılmadı, başarı 99/100.
- Karar (gözlemden eyleme) FPGA'da 1.441 ns, NEON'da 2.108 ns, ARM skalerde 10.783 ns. FPGA NEON'dan 1,46 kat hızlı.
  Bu, projede FPGA'nın aynı ağın NEON sürümünü karar başına geçtiği ilk ölçüm (LunarLander 32 b8 hls4ml IP'si NEON'dan
  1,08 kat yavaştı, `docs/hk_sonuc.md`).
- Döngü adımı FPGA'yla 9,69 µs, NEON'la 10,30 µs (%6 fark). Adımın 6,86 µs'si benzetilen fizik (RK4), yani gerçek bir
  düzenekte olmayacak bir maliyet. RK4 çıkarılınca FPGA 2,83 µs, NEON 3,43 µs.
- Önceden yazılan 12 tahminin 10'u tuttu. Tutmayan ikisi Vivado tarafında: DSP sayısı (68 yerine 80) ve güç tahmini
  (1,521 W, aralığın 0,04 W üstü). İkisinin de sebebi biliniyor, doğruluğu ve hızı etkilemiyor.

## Vivado (pbk.tcl, guvenlik_kontrol.tcl, pbkb_bitstream.tcl)

| | Tahmin | Ölçülen | Sonuç |
|---|---|---|---|
| V1 xsim | GECTI, 400 vektör 0 hata, sayaç 45 | GECTI, 0 hata, sayaç 45-45 (en çok 12 okuma) | TUTTU |
| V2 DSP | 68 | 80 (32 k1 + 36 k2 + 12 top.t1) | TUTMADI |
| V3 LUT | bütün tasarım 2.500-6.000, çekirdek 1.500-4.000 | 2.530 (%14,4), çekirdek + kabuk 2.157 | TUTTU |
| V4 zamanlama | WNS +1,0..+4,5 ns, WHS > 0 | WNS +1,561, WHS +0,028 | TUTTU |
| V5 güvenlik ve güç | GECTI, 1,38-1,48 W | GECTI (PL portu 0, DRC 0, Tj 42,5 °C), 1,521 W | yarı: güç TUTMADI |

- **V2.** Çekirdekteki 68 çarpma DSP'ye gitti. Vivado bunlara ek olarak kabuktaki 12 kısmi toplama toplayıcısını
  (`top.t1`) da boşta kalan DSP'lere koydu. Bu Vivado'nun kendi seçimi, kalan DSP'leri toplama için kullanıyor. Sonuçta
  çipin 80 DSP'sinin hepsi dolu. 64x32 çekirdeğinde (66 planlı DSP) aynı şey olursa yine 80'de durur, sığma sorunu
  yaratmaz.
- **V5.** Güç vektörsüz tahmin: her sinyal için varsayılan geçiş oranı kullanılıyor ve 80 DSP her çevrim çalışıyor
  sayılıyor. PL payı 0,150 W (1,521 - 1,371). Gerçek güç ölçülmedi.
- İlk `guvenlik_kontrol.tcl` denemesinde Vivado kendi içinde çöktü (EXCEPTION_ACCESS_VIOLATION). Tcl kabuğu yeniden
  açılıp `open_run impl_1` sonrası aynı betik GECTI dedi. Tasarımla ilgili değil.
- `pbk.tcl`'in özet satırı "DSP 0" yazıyordu (yanlış süzgeç). a69620d'de düzeltildi, yalnızca rapor satırı.

## Kart (pbk_test)

| | Tahmin | Ölçülen | Sonuç |
|---|---|---|---|
| K1 doğruluk | 400 altın 0 hata, 10.000 rastgele FPGA = ARM | 400 altın: paketleme, eylem, 9 puan, ARM, NEON 0 hata; 10.240 rastgele 0 fark, zaman aşımı 0 | TUTTU |
| K2 sayaç ve yoklama | 45 çevrim, 2-4 okuma | 45-45 çevrim, en çok 3 okuma | TUTTU |
| K3 FPGA ağ | 850-1.150 ns | 900,2 ns | TUTTU |
| K4 FPGA karar ve paketleme | 1.350-1.850 ns, paketleme 450-700 ns | 1.440,8 ns, paketleme 567,4 ns | TUTTU |
| K5 NEON ve oranlar | NEON 2.000-2.250 ns, FPGA/NEON 1,1-1,6, skaler/FPGA 5,5-8 | NEON 2.108,0 ns, 1,46, 7,48 | TUTTU |
| K6 kapalı döngü | 0 fark, ödüller bit bit aynı, başarı 99/100 | 100 × 1.000 adımda 0 fark, ödül FPGA = skaler 100/100, NEON = skaler 100/100, 99/100 | TUTTU |
| K7 döngü adımı | FPGA 8,0-10,0 µs, NEON 9,8-10,8 µs | FPGA 9,69 µs, NEON 10,30 µs | TUTTU |

- Karar süresinin dökümü: paketleme 567 ns (6 gözlemi 8 bit kelimelere çevirme) + ağ 900 ns. Ağın 450 ns'si çekirdek
  (45 çevrim), kalan ~450 ns iki AXI yazması ve yoklamalar.
- NEON sonucu önceki ARM-only koşusuyla aynı (2.105 ns, `docs/pb_arm_sonuc.md`). ARM skaler 10.783 ns (önce 10.720).
- Python'la fark: ortalama ödül kartta 842,73, Python'da 843,16. Hiçbir bölüm Python'la bit bit aynı değil, başarı
  100 bölümün 100'ünde aynı. Bu ARM-only koşusundaki farkın tamamen aynısı: kartın newlib cos/sin'i Python'dan (glibc)
  son bitte ayrılıyor ve kaotik sistem bu farkı büyütüyor. FPGA'dan gelen bir fark değil, çünkü FPGA döngüsü ARM skaler
  döngüsüyle bit bit aynı.
- Döngü adımında RK4 dışında kalan ~1,39 µs gözlem hesabı, ödül ve kayıt.

## Ne anlama geliyor

- Pendubot görevinde (en küçük yeterli 8 bit ağ 960 MAC) FPGA karar başına en iyi ARM yolundan 1,46 kat hızlı. Daha
  önceki üç klasik görevde tersiydi: orada en küçük yeterli politika (4 bit doğrusal) ARM'da FPGA'nın AXI gidiş-dönüşünden
  bile kısaydı.
- Kazanç sınırlı, çünkü kararın yarısı FPGA dışında harcanıyor: paketleme 567 ns ve AXI ~450 ns. Çekirdeğin kendisi
  450 ns. Paketleme PL'ye taşınırsa (gözlemi doğrudan PL'ye yazmak) karar ~0,9 µs'ye iner.
- hls4ml'in sığdıramadığı ağın elle yazılmış çekirdekle sığması, H3 için asıl bulgu: hls4ml'in LUT maliyeti
  çarpmalardan değil varsayılan 32 bit ara tiplerden geliyordu (`docs/pb_hls_sonuc.md`). DSP'ye dayanan sabit ağırlıklı
  bir çekirdek aynı ağı 9 kat daha az LUT'la taşıyor.
- Sıradaki ölçüm: gürbüz 64x32 ağın NEON süresi (`sw/pb_gurbuz_arm.zip`) ve 64x32 çekirdeği (`hw/pbv2_vivado.zip`).
  64x32 FPGA tahmini: bu koşudaki 1.441 ns + 81 ek çevrim (0,81 µs) ≈ 2,25 µs.
