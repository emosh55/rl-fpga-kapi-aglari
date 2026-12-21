# M2 tahmini (kart koşusundan ÖNCE yazıldı, 2026-11-20)

Amaç: H4'teki "kalibrasyon ölçümlerinden önceden hesapla, sonra kartta sına" adımı.
Bu dosya gatenet_test kartta koşmadan önce commit edildi. Sonuçlar ayrı dosyaya yazılacak;
bu dosya sonradan değiştirilmeyecek.

Dayanak ölçümler: loopback (docs/loopback_olcum.md) W=2 623.1 ns, W=3 835.4 ns, AXI okuma 180.6 ns,
yazma ~212 ns/kelime; ARM taraması (docs/kesisim_taramasi.md, results/sweep_2026-11-20.csv), -O2.

## Doğruluk
- 4 IP'nin hepsinde 200 altın vektör: eylem, skor (0x18/0x1C) ve sayaç (=4) hatası 0.
- 10.000 rastgele gözlemde FPGA kararı = ARM kararı (fark 0).

## Süre (grup medyanı / 100)
| IP | fpga_net_ns tahmini | arm_net_ns tahmini (tarama) | en_cok_okuma |
|---|---|---|---|
| cp 2x128 s0 (W=2) | 620-670 | 642 ± %5 | 1 |
| ac 2x128 s0 (W=3) | 835-880 | 540 ± %5 | 1 |
| cp 2x1024 s0 (W=2) | 620-670 | 5490 ± %5 | 1 |
| ac 2x1024 s0 (W=3) | 835-880 | 5828 ± %5 | 1 |

Gerekçe: IP'nin boru hattı 4 çevrim (40 ns). Son yazmanın onayı gelip okuma FPGA'ya ulaşana kadar
hesap bitmiş olur, bu yüzden tek okuma yeter ve süre loopback'e çok yakın kalır.
Aynı görevde 2x128 ile 2x1024 arasındaki FPGA farkı 10 ns'den az olmalı (ağ boyutu FPGA süresini değiştirmez).

## Kesişim sonucu (ağ süresi)
- CartPole 2x128: başa baş (fark ±%10 içinde).
- Acrobot 2x128: ARM yaklaşık 300 ns daha hızlı.
- 2x1024: FPGA CartPole'da ~8.5x, Acrobot'ta ~7x daha hızlı.

## Tahmin tutmazsa
- fpga_net_ns > 700 (W=2) ya da > 920 (W=3): ara bağlantı (4 IP) beklenenden yavaş; IP başına fark raporlanır.
- en_cok_okuma > 1: boru hattı okumadan uzun; sayaç ve zamanlama yeniden incelenir.
