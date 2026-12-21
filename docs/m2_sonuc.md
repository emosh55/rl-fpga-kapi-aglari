# M2 sonucu: kapı ağı IP'si kartta (2026-11-20)

Kart: Arty Z7-10, bitstream C:/fpga/m2_gn (4 IP, 100 MHz), Vitis platform arty_gn, uygulama gatenet_test (-O2).
Ham çıktı: results/m2_gatenet_2026-11-20.txt, CSV: results/m2_gatenet_2026-11-20.csv.
Tahmin bu koşudan önce yazıldı: docs/m2_tahmin.md (commit dbd5f5f). O dosya değiştirilmedi.

## Doğruluk
4 IP'nin hepsinde: 200 altın vektörde eylem, puan (0x18/0x1C), sayaç (=4) ve ARM hatası 0;
10.000 rastgele gözlemde FPGA kararı = ARM kararı (fark 0). Açılışta 0x10 = 0 (geçerli biti 0).
Böylece doğruluk zinciri difflogic → JSON → Python → C (ARM) → VHDL → kartta FPGA uçtan uca kapandı.

## Süre: tahmin ve ölçüm (grup medyanı / 100)
| IP | fpga_net tahmin | fpga_net ölçüm | arm_net tarama | arm_net ölçüm | en_cok_okuma |
|---|---|---|---|---|---|
| cp 2x128 s0 (W=2) | 620-670 | 630.7 | 642.1 | 642.3 | 1 |
| ac 2x128 s0 (W=3) | 835-880 | 840.7 | 539.5 | 539.2 | 1 |
| cp 2x1024 s0 (W=2) | 620-670 | 630.7 | 5490.5 | 5504.5 | 1 |
| ac 2x1024 s0 (W=3) | 835-880 | 840.7 | 5827.8 | 5836.1 | 1 |

- Gerçek IP loopback'ten yalnızca +7.6 ns (W=2) / +5.3 ns (W=3) yavaş; 4 çevrimlik boru hattı neredeyse tamamen
  AXI gidiş-dönüşünün içinde saklanıyor. Her kararda tek okuma yetti.
- Aynı görevde 2x128 ile 2x1024 FPGA süresi birebir aynı (fark 0 ns): FPGA süresi ağ boyutundan bağımsız.
- ARM süreleri dünkü taramayı %0.3 içinde tekrar etti.

## Kesişim (H4), ağ süresi
| Ağ | ARM / FPGA | Tahmin | Durum |
|---|---|---|---|
| CartPole 2x128 | 1.02 (FPGA 11.6 ns önde) | başa baş, ±%10 | tuttu |
| Acrobot 2x128 | 0.64 (ARM 301.5 ns önde) | ARM ~300 ns önde | tuttu |
| CartPole 2x1024 | 8.73 | ~8.5x | tuttu |
| Acrobot 2x1024 | 6.94 | ~7x | tuttu |

## Uçtan uca karar (termometre dahil)
| Ağ | FPGA karar | ARM karar | ARM / FPGA |
|---|---|---|---|
| CartPole 2x128 | 1440.7 | 1428.2 | 0.99 |
| Acrobot 2x128 | 2040.7 | 1712.8 | 0.84 |
| CartPole 2x1024 | 1440.7 | 6294.4 | 4.37 |
| Acrobot 2x1024 | 2040.7 | 7011.5 | 3.44 |

Termometre FPGA yolunda 810 / 1200 ns, yani FPGA kararının %56 / %59'u. 2x1024'te ağ hızlanması 8.7x iken
uçtan uca 4.4x kalıyor. Termometre hızlanmadan uçtan uca oranlar raporun ana sonucu olarak verilmemeli
(analiz dokümanı bölüm 3.2).

## Koşullar (raporda yazılacak)
PL adresleri strongly-ordered (0xc02), her yazma onay bekliyor; CPU 650 MHz, FCLK0 100 MHz, -O2, sıcak önbellek.
