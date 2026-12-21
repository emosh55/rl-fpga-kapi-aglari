# Yonga üstü döngü: kart sonucu (2026-11-24)

On tahmin: docs/dongu_tahmin.md (kart koşusundan önce yazıldı, değiştirilmedi). Ham çıktı: results/dongu_2026-11-24.csv.

## Kurulum
- **Vivado:** proje dongu_dg (hw/dongu.tcl), `vivado -mode tcl` ile kuruldu.
- **IP'ler:** dg_cp32 (2x32 t3) @0x43C00000, dg_cp128 (2x128 t8) @0x43C10000.
- **Vitis:** platform arty_dg, uygulama dongu_dg (kaynak sw/dongu_test.c + gen/out/dongu), -O2.
  - İlk uygulama (dongu_test) yanlışlıkla arty_gn platformuna bağlanmıştı. Derleme günlüğündeki yollardan yakalandı
    ve hiç çalıştırılmadı. Uygulama boş bir klasörde yeniden kuruldu.

## Kaynak ve güvenlik (yerleşim sonrası)
| Ölçüm | Tahmin | Sonuç | Durum |
|---|---|---|---|
| DSP | IP başına 16, toplam 32 / 80 | 16 + 16 = 32 | TUTTU |
| LUT, IP başına | 1.500-3.000 | 2x32: 2787, 2x128: 3179 | 2x128 için %6 AŞTI |
| LUT, iki IP toplamı | 2,5-6 bin | 5966 (AXI ara bağlantıyla 6488) | TUTTU |
| FF | (tahmin yok) | 2054 / 2167 (toplam 4884) | - |
| Zamanlama | WNS ≥ 0 | WNS +0,425 ns, WHS +0,024 ns | TUTTU |
| Güç | tabandan en çok +0,15 W | 1,464 W (+0,093 W), Tj 41,9 °C | TUTTU |

Güvenlik denetimi GEÇTİ: PL portu yok, DRC 0 hata. Çarpma gecikmesi 4'te kaldı, yedek plana (LAT 5) gerek olmadı.

## Doğruluk
| Koşul | Sonuç | Durum |
|---|---|---|
| 1. İki IP, 120 bölüm: adım, düştü, son durum, 512 bitlik eylem günlüğü Python modeliyle bit bit aynı | 120/120 + 120/120 | TUTTU |
| 2. PL çevrim sayacı = adım x 37 | iki IP'de de tam 37,00 çevrim/adım | TUTTU |
| 3. Aynı döngü ARM'da bit bit aynı | 120/120 + 120/120 | TUTTU |
| 4. Test bölümlerinde ortalama ödül 499,64 / 477,94 | 499,64 / 477,94 | TUTTU |

IP sabiti 0x01050025 iki IP'de de beklenen değerdi (sürüm 1, karar 5 çevrim, adım 37 çevrim).

## Süre (adım başına, 100 test bölümü)
| Ölçüm | Tahmin | 2x32 t3 | 2x128 t8 | Durum |
|---|---|---|---|---|
| PL çevrim / adım | tam 37,00 | 37,00 | 37,00 | TUTTU |
| PL, ARM'dan ölçülen ns / adım | 370-380 | 372,4 | 372,5 | TUTTU |
| ARM, aynı sabit noktalı döngü | 2x32: 550-800, 2x128: 950-1350 | 943,4 | 1394,1 | KAÇTI (ikisi de üst sınırın üstünde) |
| ARM, yalnızca fizik | 250-400 | 366,3 | 366,2 | TUTTU |

- Bölüm başına en çok 1028 yoklama okuması yapıldı. ARM bölüm bitene kadar durum yazmacını okuyor; bu bekleme
  ölçülen süreye dahil.
- 5 yazma, yoklama ve sonuç okumasının adım başına payı 2,4 ns (372,4 - 370).

### Yön tahminleri
1. **PL döngüsü kartta ölçülen her CartPole döngüsünden hızlı: TUTTU.**
   - 372,4 ns/adım. HIL (fizik ARM'da, karar FPGA'da) 1362,4 ns, yani 3,66 kat hızlı.
   - En hızlı ARM döngüsü (float doğrusal politika) 621,0 ns, yani 1,67 kat hızlı.
2. **2x32 ile 2x128'in PL süresi aynı; ARM'da 2x128 en az 300 ns yavaş: TUTTU.**
   - PL: 372,4 ve 372,5 ns.
   - ARM: 2x128, 2x32'den 450,7 ns yavaş.

### Kaçan tahminin nedeni
ARM'da karar kısmı (termometre + ağ = döngü - fizik) 2x32 için 577 ns, 2x128 için 1028 ns sürdü. Tahminde ağ ve
termometre için 2x32'de ~270-370 ns varsaymıştım.

Ağ süresi önceki ölçümlerle uyumlu: kapı başına ~2,7 ns, 2x128 ile 2x32 farkı 451 ns. Fazlalık termometrede. Bu
döngüde termometre Q8.24 tamsayılarla 64 karşılaştırma yapıyor ve sayma termometresi (thermo_count.h, 283 ns)
kullanılmadı. Tahminin 100-200 ns'lik termometre varsayımı, ölçülmemiş bir hızlı termometreye dayanıyordu. Sayma
termometresiyle ARM döngüsü yaklaşık 2x32 ~800, 2x128 ~1250 ns olurdu. Bu bir tahmin, ölçülmedi. PL yine 2,1-3,4
kat hızlı kalırdı.

## Sonuç
- Fizik, termometre, kapı ağı ve bölüm denetçisi tamamen PL'de, adım başına ARM olmadan çalışıyor.
- Sonuç Python modeliyle bit bit aynı.
- Adım süresi ağ boyutundan bağımsız: 37 çevrim = 370 ns.
- Aynı döngü ARM'da 2,5 kat (2x32) ve 3,7 kat (2x128) yavaş.
- ARM'ın fizik + karar + AXI gidiş-dönüşlü HIL döngüsünden 3,7 kat hızlı.
- Bedeli 32 DSP ve ~3 bin LUT (IP başına), güç +0,09 W.
