# Sabit yapılandırma listesi (2026-10-22, kartta doğrulandı 2026-11-16)

Kart: Digilent Arty Z7-10, `xc7z010clg400-1`, Vivado board part `digilentinc.com:arty-z7-10:part0:1.1`.
Tasarım: `hw/d3_ps.tcl` (yalnızca PS; FCLK_CLK0, M_AXI_GP0_ACLK'ya bağlı). Platform: Vitis 2024.1 `arty_ps`, domain `standalone_ps7_cortexa9_0`.

Kural (1. hafta planı, D5): her değerin nereden okunduğu yazılır, tahmin yazılmaz. Değerler kendi Vitis çalışma alanımızdan PowerShell betikleriyle okundu. Ham çıktılar `hw/d5_cikti.txt` (ilk betik) ve `hw/d5b_cikti.txt` (düzeltilmiş betik). İlk betik MMU ve boot.S için yanlışlıkla ZynqMP kopyalarını okuduğu için o iki bölüm kullanılmadı; `hw/d5_topla.txt` iki betiğin düzeltilmiş birleşimidir ve yeniden çalıştırılınca aynı değerleri tek dosyada verir. Son sütundaki değerleri `sw/timer_overhead.c` kartın üzerinde çalışırken kendisi yazdırdı (2026-11-16, ham çıktı `results/d4_timer_2026-11-16.txt`). Hepsi kaynaktan okunan değerlerle aynı çıktı.

## Saatler

| Ayar | Değer | Nereden okundu | Kartta ölçülen (2026-11-16) |
|---|---|---|---|
| CPU (APU) | 650 MHz | `export/arty_ps/hw/sdt/ps7_init.h`: `APU_FREQ 650000000`; `xparameters.h`: `XPAR_CPU_CORE_CLOCK_FREQ_HZ 650000000` | |
| Global zamanlayıcı | CPU / 2 = 325 MHz, 1 sayım = 3,077 ns | Cortex-A9 global zamanlayıcısı PERIPHCLK = CPU/2 ile sayar; ön bölücü 0. `xtime_l.h` bu BSP'de dışa aktarılmıyor | Ön bölücü 0, 325.000.000 sayım/s. **Açılışta kapalı** (ctrl=0): ölçüm programları zamanlayıcıyı kendisi açmalı |
| DDR | 525 MHz | `ps7_init.h`: `DDR_FREQ 525000000` | |
| FCLK_CLK0 (PL saati, GP0 saati) | 100 MHz | `ps7_init.h`: `FPGA0_FREQ 100000000`; bağlantı `hw/d3_ps.tcl` | |
| FCLK_CLK1–3 | Kullanılmıyor | Tasarımda bağlı değil (`hw/d3_ps.tcl`) | |
| UART | Referans 100 MHz, 115.200 baud | `ps7_init.h`: `UART_FREQ 100000000`; `xparameters.h`: `XPAR_UART0_CLOCK_FREQ 0x5f5e100` | |

## Önbellek ve MMU

Derlenen dosyalar `bsp/libsrc/standalone/src/arm/cortexa9/gcc/boot.S` ve `.../cortexa9/gcc/translation_table.S` (kanıt: `bsp/libsrc/build_configs/gen_bsp/build.ninja`). Not: aynı `libsrc` klasöründe ZynqMP ve Versal kopyaları da var; onlar derlenmiyor ve bu çipe ait değil.

| Ayar | Değer | Nereden okundu | Kartta ölçülen (2026-11-16) |
|---|---|---|---|
| L1 komut ve veri önbelleği, MMU | Açık | `boot.S` satır 121: `CRValMmuCac = 0b01000000000101` (M, C, I bitleri); satır 291–293 SCTLR'ye yazılıyor | MMU=1, D-cache=1, I-cache=1 ✓ (dal tahmini de açık: SCTLR.Z=1) |
| L2 önbellek (PL310) | Açık | `boot.S` satır 126–128 (`L2CCAuxControl = 0x72360000`, önceden getirme açık; `L2CCControl = 0x01`) ve satır 303 sonrası, `#if USE_AMP!=1` koşuluyla | L2=1 ✓ |
| MMU, DDR bölgesi | Normal bellek, iç ve dış write-back write-allocate, paylaşımlı | `translation_table.S` satır 113: `SECT + 0x15de6` → TEX=101, C=0, B=1, S=1, AP=11 | `0x00115de6` ✓ |
| MMU, PL bölgesi GP0 (0x40000000–0x7FFFFFFF) | **Strongly-ordered** (device değil), çalıştırılabilir (XN=0) | `translation_table.S` satır 125: `SECT + 0xc02` → TEX=000, C=0, B=0, AP=11 | `0x40000c02` ✓ |
| MMU, PL bölgesi GP1 (0x80000000–0xBFFFFFFF) | Strongly-ordered | `translation_table.S` satır 130: `SECT + 0xc02` | `0x80000c02` ✓ |

PL bölgesiyle ilgili not: Planın uyardığı gibi özet yoruma değil satırdaki sayıya bakıldı. `0xc02` değerinin TEX=000, C=0, B=0 bitleri ARMv7'de strongly-ordered demek; "device" olsaydı B=1 olurdu (`0xc06`). Bu BSP sürümünde (standalone v9.1) PL bölgesi strongly-ordered. Sonuç: ARM'in AXI-Lite üzerinden PL'ye yaptığı her okuma ve yazma, işlem tamamlanana kadar bekler; yazmalar tampona alınmaz. Bu ayar bütün oyuncular için aynı olduğu için karşılaştırma adil kalır; ölçülen PS–PL gecikmesi bu ayarı içerir ve raporda yazılmalı.

## Çekirdek

| Ayar | Değer | Nereden okundu | Kartta ölçülen (2026-11-16) |
|---|---|---|---|
| Uygulamanın çalıştığı çekirdek | CPU0 (`ps7_cortexa9_0`) | Platform domain'i `standalone_ps7_cortexa9_0` | core=0 ✓ |
| İkinci çekirdek (CPU1) | Kullanılmıyor | Uygulama tek domain'li; CPU1 için uygulama yok | |

## Derleyici ve bayraklar

| Ayar | Değer | Nereden okundu |
|---|---|---|
| Derleyici | `arm-xilinx-eabi-gcc` 12.2.0 (Vitis 2024.1 ile gelen) | `arm-none-eabi-gcc.exe --version` |
| Mimari bayrakları | `-mcpu=cortex-a9 -mfpu=vfpv3 -mfloat-abi=hard -DSDT` | `hello/build/compile_commands.json` |
| `-ffast-math` | Yok | Aynı derleme komutu |
| BSP optimizasyonu | `-O2` | `bsp/libsrc/.../compile_commands.json` |
| Uygulama optimizasyonu | Vitis varsayılanı `-O0 -g3`; komutta `-O2`'den sonra geldiği için geçerli olan `-O0`. **Ölçüm programlarında `USER_COMPILE_OPTIMIZATION_LEVEL` `-O2` yapılacak** | `hello/src/UserConfig.cmake`, `hello/build/compile_commands.json` |

## Araç ve BSP sürümü

| Ayar | Değer | Nereden okundu |
|---|---|---|
| Vivado / Vitis | 2024.1, Windows 11 (donanım bilgisayarı, eğitim makinesinden ayrı) | Kurulum |
| BSP | standalone v9.1, SDT akışı | `bsp.yaml`: `standalone_v9_1`; derleme komutunda `-DSDT` |

## Güç tabanı (güvenlik betiği)

| Tasarım | Çip gücü | Tahmini eklem sıcaklığı | Nereden okundu |
|---|---|---|---|
| `d3_ps` (yalnızca PS, 2026-11-16) | 1,371 W | 40,8 °C | `hw/guvenlik_kontrol.tcl`, `report_power` (Vivado tahmini, ölçüm değil) |

Sonraki her tasarımın gücü bu tabandan en fazla 0,3 W yüksek olabilir (sınır 1,671 W); betik bunu kendisi denetler. Taban değişirse betikteki `guv_taban` satırı commit ile değişir.

## Açık kalanlar

- Çapraz okuma: bu dosyayı yazmayan takım arkadaşı okuyup onaylayacak (plan, ortak işler).
