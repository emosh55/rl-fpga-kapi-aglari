# Zamanlayıcı yükü (D4, 2026-11-16)

Kart: Arty Z7-10, CPU0, 650 MHz. Program: `sw/timer_overhead.c`, `-O2 -g3`, `-mcpu=cortex-a9 -mfpu=vfpv3 -mfloat-abi=hard`, JTAG ile Vitis 2024.1'den çalıştırıldı. Ham çıktı: `results/d4_timer_2026-11-16.txt`.

| | Sayım | ns |
|---|---|---|
| En küçük | 13 | 40,0 |
| Medyan | 13 | 40,0 |
| p99 | 15 | 46,2 |
| En büyük | 15 | 46,2 |

- Ölçülen şey: Cortex-A9 global zamanlayıcısının art arda iki okuması arasındaki fark, 10.000 çift (1.000 ısınma okumasından sonra).
- Saat: global zamanlayıcı PERIPHCLK = CPU/2 = 325 MHz ile sayıyor, ön bölücü 0, yani 1 sayım = 3,077 ns. Çözünürlük bu.
- Okuma yöntemi: 2024.1 SDT BSP'si `xtime_l.h` dosyasını dışa aktarmıyor. Program yazmaçları (0xF8F00200/04) doğrudan, `XTime_GetTime()` ile aynı yöntemle okuyor: üst kelime, alt kelime, yine üst kelime; üst değiştiyse tekrar.
- **Global zamanlayıcı açılışta kapalı** (kontrol yazmacı 0). Bu BSP'de onu açan bir şey yok. Her ölçüm programı başta zamanlayıcıyı kendisi açmalı (`timer_overhead.c` bunu yapıyor).

## Ölçüm protokolüne etkisi

Plan kuralı: süresi zamanlayıcı yükünün 10 katından kısa olan kararlar tek tek değil, 100 kararlık gruplar hâlinde ölçülür. Yük medyanı 40 ns olduğu için eşik **400 ns** (p99'a göre 462 ns). Bir kararın süresi bundan kısaysa 100 kararlık grup süresi ölçülüp 100'e bölünür; uzunsa tek tek ölçülebilir ve ölçülen süreden 40 ns yük düşülür.
