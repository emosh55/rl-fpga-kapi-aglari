# hls4ml IP'leri kartta: sonuç (2026-11-23)

Ön kayıtlı tahmin: docs/hk_tahmin.md (koşudan önce yazıldı, değiştirilmedi). Ham çıktı: results/hk_test_2026-11-23.csv.
Kurulum tahmin dosyasındaki gibi: dört hls4ml IP'si tek bitstream'de (proje C:/fpga/h3_hk, platform arty_hk), kart
programı sw/hk_test.c, -O2. Süre 100'lük grupların medyanı / 100, 1024 rastgele gözlem.

## Akış ve bir sorun
- Vivado GUI'de h3_hk.tcl üç kez "ERROR: [Common 17-180] Spawn failed: No error" ile durdu (update_compile_order,
  launch_simulation, create_bd_design). Bu, GUI'nin arka planda dosya ayrıştırmasından geliyor; tasarımla ilgisi yok.
  Betik bu hatayı yakalayacak şekilde düzeltildi (179d612, 04d5a93). Asıl çözüm Vivado'yu GUI'siz çalıştırmak:
  `vivado.bat -mode tcl`, sonra h3_hk.tcl, guvenlik_kontrol.tcl, h3b_bitstream.tcl aynı kabukta. Böyle hiç hata olmadı.
  Bundan sonraki bitstream'ler için önerilen yol bu.

## Doğruluk
- xsim, gerçek HLS çekirdeği + kabuk, 200 altın vektör: 4/4 GEÇTİ, 0 hata.
- Kartta her IP'de 200 altın gözlem: paketleme, eylem, puanlar ve ARM 0 hata; NEON (ll_32) 0 hata.
  10.000 rastgele gözlemde FPGA kararı = ARM kararı, 4/4.
- Yalnızca ARM float doğrusal ağlar: LunarLander NEON = skaler (10.000 gözlem). CartPole ve Acrobot için NEON sürümü yok.
- PL sayacı (start'tan sonuç hazır olana kadar çevrim): cp_lin4 3, ac_lin4 3, ll_lin4 4, ll_32 13; her gözlemde sabit.
- Her kararda sonuç ilk okumada hazırdı (en çok 1 okuma), ll_32 dahil.

## Kaynak
Yönlendirme sonrası (report_utilization):

| IP | LUT | FF | OOC çekirdek LUT (hls4ml_sonuc.md) |
|---|---|---|---|
| cp_lin4 | 195 | 252 | 86 |
| ac_lin4 | 263 | 285 | 112 |
| ll_lin4 | 479 | 414 | 293 |
| ll_32 | 8.395 | 5.032 | 8.678 |
| AXI ara bağlantı | 536 | 632 | |
| Toplam | 9.884 | 6.648 | |

- AXI-Lite kabuğu yaklaşık 110-190 LUT ekliyor. ll_32'de bağlam içinde çekirdek OOC'den biraz küçük çıktı.
- DSP 0, BRAM 0.
- Güvenlik kontrolü (guvenlik_kontrol.tcl, yönlendirilmiş tasarım) GEÇTİ: PL portu 0, DRC 0 hata / kritik uyarı,
  WNS +0.200 ns, WHS +0.025 ns, çip gücü 1.455 W (yalnızca-PS taban 1.371 W, +0.084 W), eklem sıcaklığı 41.8 °C.
  WNS M3'ten (+0.70) dar: ll_32'nin uzun toplayıcı zincirleri; yine de pozitif.

## Süre (ns)
| IP | W | Paketleme | FPGA ağ (hazır kelime) | FPGA karar | ARM aynı ağ, skaler | ARM NEON |
|---|---|---|---|---|---|---|
| CartPole lin b4 | 1 | 326.8 | 420.2 | 722.6 | 330.5 | |
| Acrobot lin b4 | 2 | 577.6 | 630.4 | 1200.2 | 650.9 | |
| LunarLander lin b4 | 2 | 758.9 | 630.4 | 1382.5 | 869.3 | |
| LunarLander 32 b8 | 2 | 760.7 | 630.4 | 1382.2 | 3702.2 | 1279.7 |

Yalnızca ARM, float doğrusal: CartPole 124.4, Acrobot 457.2, LunarLander 651.7 (NEON 533.0).

## Tahminlerle karşılaştırma
| Tahmin | Sonuç | |
|---|---|---|
| xsim 4/4, kartta 0 hata, FPGA = ARM | 4/4, 0 hata | TUTTU |
| Sayaç cp/ac 3-5, ll_lin4 4-6, ll_32 13-15 | 3 / 3 / 4 / 13 | TUTTU |
| Toplam LUT 9.500-12.000, WNS > 0 | 9.884; WNS +0.200 ns | TUTTU |
| Güvenlik GEÇER, güç tabanın en çok 0.3 W üstünde | GEÇTİ, +0.084 W (1.455 W), 41.8 °C | TUTTU |
| Paketleme CP 100-250, AC 150-350, LL 200-450 | 327 / 578 / 759-761 | TUTMADI (1.3-1.7x üstünde) |
| FPGA ağ W=1 400-450, W=2 610-660, ll_32 610-830 | 420 / 630 / 630 | TUTTU |
| FPGA karar CP 520-690, AC 780-980, LL lin 830-1080, ll_32 830-1270 | 723 / 1200 / 1383 / 1382 | TUTMADI (paketleme yüzünden) |
| ARM skaler CP 315-350, AC 615-680, LL 850-940, ll_32 3530-3900; NEON 1210-1340 | 331 / 651 / 869 / 3702; 1280 | TUTTU |
| ARM float CP 124, AC 456, LL 652 (NEON 533), %5 içinde | 124 / 457 / 652 (533) | TUTTU |
| Yön 1: ARM'ın en hızlı doğrusal kararı her görevde FPGA'dan hızlı | 5.8x / 2.6x / 2.6x | TUTTU |
| Yön 2: aynı tamsayı doğrusal ağda CP ve AC'de ARM önde | 2.19x / 1.84x | TUTTU |
| Yön 2: LunarLander'da ikisi %15 içinde | ARM 1.59x önde | TUTMADI |
| Yön 3: ll_32'de FPGA, NEON'dan 1.0-1.6x hızlı | FPGA NEON'dan 1.08x yavaş | TUTMADI |
| Yön 3: ll_32'de FPGA, skalerden 3-4.5x hızlı | 2.68x | TUTMADI |

## Bulgular
1. **IP'ler doğru ve küçük.** Dört IP gerçek donanımda ARM ile bit bit aynı karar veriyor. Doğrusal IP'ler kabukla
   birlikte 195-479 LUT; kapı ağlarının en küçük yeterli IP'leriyle aynı mertebede.
2. **Karar süresini belirleyen, ağ değil, girişin ARM'da nicemlenmesi.** Paketleme (float gözlemi ölçekleme, int8'e
   yuvarlama, kelimeye dizme) CartPole'da 327 ns ve bu, ARM'daki tamsayı doğrusal kararın tamamıyla (331 ns) neredeyse aynı.
   Yani ARM'daki doğrusal ağın kendisi 4-110 ns tutuyor; FPGA'ya göndermek bunun yerine 420-630 ns AXI gidiş-dönüşü ekliyor.
   PL'deki hesap 3-13 çevrim (30-130 ns).
3. **hls4ml ile H3 kural 1 tutuyor.** Her görevde ARM'daki en hızlı doğrusal karar (float, NEON dahil), aynı görevin
   hls4ml IP'siyle FPGA kararından 2.6-5.8x hızlı.
4. **MLP'de bile bu kurulumda FPGA NEON'u geçemedi.** ll_32 (384 MAC) FPGA'da 1382 ns, NEON'da 1280 ns. FPGA skaler
   ARM'dan 2.68x hızlı ama NEON'dan 1.08x yavaş. Fark paketlemeden: FPGA'nın ağ kısmı (630 ns) NEON'un yarısı.
5. Bu sonuçlar "gözlem nerede yaşıyor" çerçevesini destekliyor. Gözlem ARM'da float olarak doğuyorsa küçük politikalar
   için FPGA'ya gitmek kayıp. Gözlem PL'de (sensör arayüzü, PL'deki fizik modeli) zaten tamsayıysa hls4ml IP'si kararı
   30-130 ns'de verir. Bu ikinci durum hls4ml IP'leriyle ölçülmedi; kapı ağıyla tamamen yonga üstü döngü için bkz. docs/dongu_sonuc.md.

## Neden paketleme tahminden yavaş (ölçülmedi, aday)
- hkN_pack her boyutta bir float bölme yapıyor (`/ sd[j]`), ayrıca iki karşılaştırma ve aşağı yuvarlama dalı var.
  Cortex-A9'da float bölme yavaş; boyut başına 80-95 ns ölçüldü (CP 82, AC 96, LL 95). Tahmin aralıkları boyut başına yaklaşık 25-60 ns demekti.
- Bölme yerine önceden hesaplanmış `32/sd` ile çarpma ve dalsız kırpma hızlandırır. Ama float sonuç son bitte değişebilir;
  Python nicemlemesiyle bit eşitliği yeniden kanıtlanmalı. Bu, ARM tamsayı ağını da aynı oranda hızlandırır, yani
  karşılaştırmanın yönünü değiştirmez.

## Sıradaki
- Karşılaştırma tablosu + kesişim grafiği: kapı ağı IP'leri, hls4ml IP'leri, ARM skaler / NEON / float.
- İstenirse: dalsız, bölmesiz paketleme (bit eşitliğiyle) ve yeniden ölçüm; güç ölçümü (USB ölçer).
