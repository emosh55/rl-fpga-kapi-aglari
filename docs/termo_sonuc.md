# Sayım termometresi kartta: CartPole ve Acrobot uçtan uca kararlar (2026-11-20, Türkiye saatiyle 21 Kasım 00:52)

Program: sw/gatenet_thermo.c. Platform: arty_gn (M2 bitstream'i, yeni bitstream yok). Derleme -O2, uyarı yok.
Ham çıktı: results/m2_termo_2026-11-20.csv. Süreler 100'lük grupların medyanının 100'e bölünmesiyle bulundu.
Sayım termometresi sw/thermo_count.h'de: sıralı eşikler, tamsayı anahtar üzerinde sayım ve maske.
-O3 tekrarı yapılmadı, çünkü M3'te -O3 ARM sürelerini en fazla %2 değiştirmişti (docs/m3_sonuc.md).

## Doğruluk (hepsi GEÇTİ)
- 4 IP (cp/ac 2x128 t8, cp 2x1024 t23, ac 2x1024 t18):
  - 100.000 zorlayıcı gözlemde sayım termometresi sözleşme termometresiyle aynı.
  - 10.000 gözlemde FPGA (sayım) = ARM.
- Seçilmiş tau'lu 8 ağ, yalnızca ARM'da (cp 2x32 t3, 2x64 t3, 2x128 t2, 2x512 t8; ac 2x48 t3, 2x64 t2, 2x128 t2, 2x512 t6):
  - 200 altın vektörde hata 0.
  - Termometre eşitliği sağlandı.
  - 10.000 gözlemde ARM (sayım) = policy_from_obs.

## Termometre (ns)
| Görev | D | sözleşme (eski) | tamsayı | sayım | hızlanma |
|---|---|---|---|---|---|
| CartPole | 4 | 853.8 | 886.7 | 283.0 | 3.0x |
| Acrobot | 6 | 1240.9 | 1292.8 | 407.6 | 3.0x |
| LunarLander (M3) | 8 | 1568.4 | 1623.8 | 471.0 | 3.3x |

## IP'ler: ağ ve uçtan uca karar, sayım termometresiyle (ns)
| Ağ | FPGA ağ | ARM ağ | FPGA karar | ARM karar | ARM / FPGA (karar) | M2'deki oran (eski termometre) |
|---|---|---|---|---|---|---|
| cp 2x128 t8 | 630.7 | 642.2 | 900.2 | 917.0 | 1.02 | 0.99 |
| ac 2x128 t8 | 840.7 | 539.1 | 1224.0 | 940.6 | 0.77 | 0.84 |
| cp 2x1024 t23 | 630.7 | 5499.9 | 900.2 | 5780.4 | 6.42 | 4.37 |
| ac 2x1024 t18 | 840.7 | 5827.6 | 1223.8 | 6242.2 | 5.10 | 3.44 |

FPGA ve ARM ağ süreleri M2'yi %0.2 içinde tekrar etti. Her kararda tek okuma yetti.

## Yeten en küçük kapı ağları, yalnızca ARM'da
FPGA kararının süresi ağ boyutundan bağımsız (M2: 2x128 ve 2x1024 aynı). Bu yüzden karşılaştırmada aynı görevin
2x128 IP'sinin kararı kullanıldı.

| Ağ | kapı | 5 tohum test norm | ARM ağ | ARM karar (sayım) | FPGA karar | FPGA / ARM |
|---|---|---|---|---|---|---|
| cp 2x32 t3 | 63 | 0.9995 | 187.5 | 457.0 | 900.2 | 1.97 (ARM önde) |
| cp 2x64 t3 | 122 | 0.997 | 301.8 | 570.5 | 900.2 | 1.58 |
| cp 2x128 t2 | 248 | 0.998 | 661.2 | 919.0 | 900.2 | 0.98 |
| cp 2x512 t8 | 996 | 0.980 | 2953.0 | 3229.2 | 900.2 | 0.28 (FPGA önde) |
| ac 2x48 t3 | 92 | 0.973 | 196.2 | 594.9 | 1224.0 | 2.06 (ARM önde) |
| ac 2x64 t2 | 126 | 0.978 | 310.3 | 700.7 | 1224.0 | 1.75 |
| ac 2x128 t2 | 252 | 0.993 | 768.3 | 1152.8 | 1224.0 | 1.06 |
| ac 2x512 t6 | 1008 | 0.994 | 3186.1 | 3568.9 | 1224.0 | 0.34 (FPGA önde) |

Analiz dokümanı bölüm 7'de, kart öncesinde, yeten en küçük ağlar için ağ süresi ~160 / ~230 ns ve FPGA ağına göre ARM
3.5-4x önde diye kaba bir tahmin vardı. Bu tahmin ayrı bir dosyaya önceden kaydedilmemişti. Ölçülen ağ süreleri
187.5 / 196.2 ns, oranlar 3.4x / 4.3x; tahmin kabaca tuttu.
ARM'da kapı başına süre 2.1-3.2 ns (taramadaki 2.7-2.9 ile uyumlu).

## Üç görev birlikte: gözlemden eyleme karar (ns)
| Görev | float doğrusal (ARM) | 4 bit doğrusal (ARM) | yeten en küçük kapı ağı, ARM | aynı ağ, FPGA |
|---|---|---|---|---|
| CartPole | 124.3 | 331.2 | 457.0 (2x32 t3) | 900.2 |
| Acrobot | 457.8 | 646.8 | 594.9 (2x48 t3) | 1224.0 |
| LunarLander | 651.8 | 894.2 | 2050.3 (2x256 t8) | 1562.2 |

- Üç görevde de en hızlı karar, ARM'daki float doğrusal politikanın.
- Kapı ağı FPGA'da yalnızca LunarLander'da, yalnızca kapı ağının ARM'daki haline göre önde (1.31x).
  CartPole ve Acrobot'ta yeten en küçük kapı ağı ARM'da FPGA'dan yaklaşık 2 kat hızlı.
- Acrobot'ta yeten en küçük kapı ağı ARM'da 4 bit doğrusal politikadan hızlı (595 ile 647 ns). Nedeni, tamsayı giriş
  nicemlemesinin pahalı olması (docs/h3_arm_sonuc.md).
