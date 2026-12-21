# M3 sonucu: LunarLander kapı ağları kartta (2026-11-20)

Tahmin önceden kaydedildi: docs/m3_tahmin.md (3c43f6b). Ham çıktı: results/m3_lunar_2026-11-20.csv.
Bitstream: hw/m3_lunar.tcl (proje m3_ll), güvenlik kontrolü GEÇTİ (1.395 W, taban 1.371 W; Tj 41.1 °C;
WNS +0.703 ns, WHS +0.051 ns; DRC 0; PL pini yok). Kaynak: gn_ll256 580 LUT / 585 FF, gn_ll1024 1845 LUT / 1424 FF
(toplam tasarım 2940 LUT, çipin ~%17'si). Platform arty_ll, uygulama gatenet_m3, -O2.

## Doğruluk (hepsi GEÇTİ)
- İki IP: 200 altın vektörde eylem, 4 puan (0x18, 0x1C), PL sayacı (=4) ve ARM eylemi hatası 0;
  10.000 rastgele gözlemde FPGA = ARM (sözleşme ve sayım termometresiyle); 100.000 zorlayıcı gözlemde
  sayım termometresi = sözleşme termometresi.
- Yalnızca ARM'da ölçülen üç ağ (2x128 t4, 3x128 t4, 2x512 t8): 200 altın vektör, termometre eşitliği,
  10.000 gözlemde ARM(sayım) = policy_from_obs; hata 0.

## Süre (100'lük grup medyanı / 100)
| Ağ | Kapı | FPGA ağ | ARM ağ | FPGA/ARM hız (ağ) | FPGA karar (sayım) | ARM karar (sayım) | Uçtan uca hız |
|---|---|---|---|---|---|---|---|
| 2x128 t4 (yetmiyor, 0/5) | 250 | 1050.6* | 722.2 | ARM 1.45x | 1562.2* | 1235.4 | ARM 1.26x |
| 3x128 t4 (4/5) | 370 | 1050.6* | 871.4 | ARM 1.21x | 1562.2* | 1398.1 | ARM 1.12x |
| **2x256 t8 (yeten en küçük, 5/5)** | 503 | 1050.6 | 1512.2 | **FPGA 1.44x** | 1562.2 | 2050.3 | **FPGA 1.31x** |
| 2x512 t8 | 1005 | 1050.6* | 3173.0 | FPGA 3.02x | 1562.2* | 3690.3 | FPGA 2.36x |
| 2x1024 t16 | 2009 | 1050.6 | 6431.7 | FPGA 6.12x | 1562.3 | 6951.4 | FPGA 4.45x |

\* FPGA süresi ağ boyutundan bağımsız (2x256 ve 2x1024 IP'lerinde aynı: 1050.6 ns), yalnızca ARM'da ölçülen ağlar için
2x256 IP'sinin değeri kullanıldı. en_cok_okuma = 1 (her iki IP).

Termometre (D=8): eski 1568.4 ns, tamsayı 1623.8 ns, sayım 471.0 ns (3.3 kat hızlı, aynı bitler).

## Tahminle karşılaştırma
| Tahmin (m3_tahmin.md) | Ölçüm | Sonuç |
|---|---|---|
| fpga_net_ns 1030-1100, iki IP arası fark < 10 ns | 1050.6 / 1050.6 | TUTTU |
| en_cok_okuma = 1 | 1 / 1 | TUTTU |
| 2x256 arm_net_ns 1350-1470 | 1512.2 | TUTMADI (+%3, FPGA lehine) |
| 2x1024 arm_net_ns 5400-5850 | 6431.7 | TUTMADI (+%10, FPGA lehine) |
| 2x256 ağ oranı 1.25-1.40 | 1.44 | biraz üstünde |
| 2x1024 ağ oranı 5.0-5.6 | 6.12 | üstünde |
| W=4 kesişim 360-390 kapı; 2x128 ARM, 2x256 FPGA tarafında | 2x128 ve 3x128 ARM, 2x256 FPGA tarafında | TUTTU |
| uçtan uca (eski termometre) 2x256 FPGA 1.10-1.20x | 3093.1 / 2641.4 = 1.17x | TUTTU |

ARM'da kapı başına süre W=4'te beklenenden yüksek: 2x128 2.89, 2x256 3.01, 2x512 3.16, 2x1024 3.20 ns/kapı
(CartPole/Acrobot taramasında 2.68-2.85). 3x128 ise 2.36 ns/kapı. Kapı başına maliyet genişlikle artıyor;
olası neden büyük ağların C kodunun L1 komut önbelleğini (32 KB) aşması. Henüz doğrulanmadı.

## Anlamı (H4)
- LunarLander'da 5/5 tohumda 0.90'ı geçen en küçük kapı ağı (2x256, 503 kapı) FPGA'da hem ağ olarak (1.44x)
  hem uçtan uca (1.31x, sayım termometresiyle) daha hızlı. Üç görev içinde yeten en küçük ağın FPGA'yı öne
  geçirdiği tek durum bu.
- 370-380 kapılık ağlar (3x128, 2x192; 4/5 tohum geçiyor) tam kesişimde, ARM biraz önde.
- Uyarı (H3, results/klasik_*): aynı görevde 4 bitlik doğrusal politika (32 çarpma) ustayla aynı puanı alıyor.
  Bu yüzden "FPGA kazanıyor" sonucu yalnızca kapı ağları arasında geçerli; en iyi ARM çözümüyle kıyas ayrıca ölçülmeli.

## -O3 kontrolü (analiz dokümanı 3.1)
Aynı bitstream ve program, UserConfig -O3 (kod 141 KB'tan 154 KB'a büyüdü). İki ardışık koşu; sayım termometresi, ağ ve
karar süreleri iki koşuda birebir aynı (yalnızca eski termometre ±%1.5 oynuyor). Doğruluk yine 5/5 GEÇTİ.

| Ölçüm | -O2 | -O3 | Fark |
|---|---|---|---|
| FPGA ağ (W=4) | 1050.6 | 1040.6 | −%1.0 |
| ARM ağ 2x128 / 3x128 / 2x256 | 722.2 / 871.4 / 1512.2 | 716.3 / 856.1 / 1499.1 | −%0.8 / −%1.8 / −%0.9 |
| ARM ağ 2x512 / 2x1024 | 3173.0 / 6431.7 | 3158.9 / 6415.3 | −%0.4 / −%0.3 |
| Sayım termometresi | 471.0 | 475.8 | +%1.0 |
| Uçtan uca 2x256 (ARM/FPGA) | 1.31 | 1.30 | — |
| Uçtan uca 2x1024 (ARM/FPGA) | 4.45 | 4.41 | — |

Sonuç: -O3, ARM süresini en fazla %2 değiştiriyor; H4 sonuçları derleyici seviyesine duyarlı değil.
