# M3 tahmini: LunarLander IP'leri (kart koşusundan ÖNCE yazıldı, 2026-11-20)

Amaç: M2'deki gibi, ölçümden önce kalibrasyon verisinden hesapla, sonra kartta sına.
Bu dosya LunarLander IP'li bitstream kartta koşmadan önce commit edildi ve sonradan değiştirilmeyecek.
Sonuçlar ayrı dosyaya (docs/m3_sonuc.md) yazılacak.

Hangi ağlar: LunarLander'da 5 tohumun hepsinde 0.90'ı geçen en küçük ağ ve 2x1024 (tohum 0).
lunar_tarama.sh'e göre bunlar 2x256 tau 8 (503 kapı) ve 2x1024 tau 8 (2018 kapı).
lunar_ek.sh secilen tau'yu değiştirirse tahmin, aşağıdaki formülle o ağın kullanılan kapı sayısına uygulanır
(formül ağ seçilmeden önce sabitlendi).

Dayanak: loopback W=3 835.4 ns, yazma ~212 ns/kelime (docs/loopback_olcum.md); M2'de gerçek IP loopback'ten
+5..8 ns yavaş (docs/m2_sonuc.md); ARM ağ süresi kullanılan kapıyla doğrusal, 2.68-2.85 ns/kapı, sabit ~0
(docs/kesisim_taramasi.md), -O2. LunarLander: 8 boyut x 16 eşik = 128 bit, W=4, 4 eylem (0x1C = puan2 | puan3<<16).

## Doğruluk
- Her LunarLander IP'sinde 200 altın vektör: eylem, puan (0x18 ve 0x1C) ve sayaç (=4) hatası 0.
- 10.000 rastgele gözlemde FPGA kararı = ARM kararı.
- GHDL (bulut): 2x128 t4, 2x256 t8, 2x1024 t8 tohum 0, 1000'er vektör, 0 hata (gen/check_vhdl.py).

## Süre (grup medyanı / 100)
| Ağ | fpga_net_ns | arm_net_ns | FPGA / ARM hız oranı (ağ) |
|---|---|---|---|
| ll 2x256 t8 (503 kapı, W=4) | 1030-1100 | 1350-1470 | 1.25-1.40 (FPGA önde) |
| ll 2x1024 t8 (2018 kapı, W=4) | 1030-1100 | 5400-5850 | 5.0-5.6 |
| genel kural | 1030-1100, ağ boyutundan bağımsız | kapı x 2.68-2.90 ns | |

- Aynı bitstream'de iki LunarLander IP'si arasındaki FPGA farkı 10 ns'den az; en_cok_okuma = 1.
- W=4 için kesişim: yaklaşık 360-390 kapı. Yani 2x128 (250 kapı, yetmiyor) ARM tarafında, yeten en küçük ağ
  (2x256, 503 kapı) FPGA tarafında kalır. Bu, üç görev içinde yeten en küçük ağın FPGA'yı öne geçirdiği ilk durum.
- Uçtan uca (termometre dahil): termometre iki tarafta da ARM'da çalıştığı için oran küçülür. Eski termometreyle
  (boyut başına ~200 ns, D=8 için ~1600 ns) 2x256'da uçtan uca FPGA 1.10-1.20 kat önde; sayım termometresi
  daha hızlıysa oran büyür.

## Tahmin tutmazsa
- fpga_net_ns > 1100: 4. kelimenin yazması ya da ara bağlantı beklenenden yavaş; kelime başına süre yeniden ölçülür.
- arm_net_ns kapı başına 2.9 ns'nin üstünde: W=4'te giriş bitlerini okumak pahalı; C kodu incelenir.
- en_cok_okuma > 1: boru hattı okumadan uzun; sayaç ve zamanlama yeniden incelenir.
