# H3 kart tahmini: klasik öğrenci ağları ARM'da (kart koşusundan ÖNCE yazıldı, 2026-11-20)

Amaç: M2 ve M3'teki gibi önce tahmin, sonra kart. Bu dosya `klasik_arm` kartta koşmadan önce commit edildi ve
sonradan değiştirilmeyecek. Sonuçlar ayrı dosyaya (docs/h3_arm_sonuc.md) yazılacak.

Neden: H3 1. adımda (e963770) klasik öğrenciler üç görevde de uzmana yetişti, 4 bitlik **doğrusal** politika dahil
(CartPole 8 MAC 1.0, Acrobot 18 MAC 0.974, LunarLander 32 MAC 0.994; tohum 0 test). Kapı ağlarının FPGA kazancı
"yeten en küçük kapı ağı" ile ölçüldü; bu ölçüm, aynı görevi çözen en küçük klasik politikanın ARM'daki süresini verir.

Program: sw/klasik_arm.c, platform arty_ps (bitstream yok), -O2. 16 ağ (tohum 0): her görevde lin b4, lin b8,
lin float, bir küçük MLP b8, bir büyük MLP b8; LunarLander'da 64x64 float da var (gen/gen_klasik_c.py).
Süre = gözlemden eyleme (giriş ölçekleme + ap_fixed<8,3> nicemleme + ağ + argmax), 100'lük grup medyanı / 100.
Bilgisayar doğrulaması (gen/check_klasik_c.py --oyun): 16 ağ x 50000 gözlem 0 hata (UBSan dahil); C kodu kapalı
döngüde 100 test tohumunda eğitimdeki test_R'yi 16 ağın hepsinde birebir verdi.

Dayanak: Cortex-A9 667 MHz (1.5 ns/çevrim); M3'te sayım termometresi D=8 için 471 ns (boyut başına ~59 ns,
benzer iş: float işlem + karşılaştırma); kapı ağında kapı başına 2.7-3.2 ns. Burada boyut başına bir float bölme
(VDIV, ~15 çevrim) var; tamsayı MAC başına iki yükleme + bir çarp-topla.

## Doğruluk
- 16 ağın hepsinde 200 altın gözlemde eylem hatası 0.

## Süre (arm_karar_ns)
| Ağ | MAC | Tahmin (ns) | Aynı görevde FPGA kararı (yalnız ağ, termometre hariç) |
|---|---|---|---|
| CartPole lin b4 / b8 / float | 8 | 150-350 | 631 (M2) |
| Acrobot lin b4 / b8 / float | 18 | 200-450 | 841 (M2) |
| LunarLander lin b4 / b8 / float | 32 | 250-650 | 1051 (M3) |
| CartPole 16 b8 | 96 | 400-900 | |
| Acrobot 16 b8 | 144 | 600-1300 | |
| CartPole 16x16 b8 / Acrobot 16x16 b8 / LunarLander 32 b8 | 352 / 400 / 384 | 1100-3000 | |
| LunarLander 64x64 b8 | 4864 | 14000-30000 | |
| LunarLander 64x64 float | 4864 | 25000-90000 | |

Kurallar (tahminin asıl iddiası):
1. Üç görevde de doğrusal politikanın ARM'daki kararı, aynı görevin FPGA kararından (yalnızca AXI gidiş-dönüşü,
   termometre hariç) kısa. Yani bu görevlerde, ARM'dan AXI ile çağrılan hiçbir FPGA hızlandırıcı doğrusal politikayı
   geçemez; çünkü yalnızca iletişim bile daha uzun.
2. Doğrusal ağlarda bit genişliği süreyi az değiştirir: b4 ile b8 arasında fark %15'ten az (ikisi de int8 tablo,
   int32 işlem). Float doğrusal, tamsayı doğrusalın %60-%140'ı arasında (giriş bölmesi baskın).
3. MLP'lerde süre MAC ile kabaca doğrusal: tamsayı 3-6 ns/MAC, float 5-18 ns/MAC.

## Tahmin tutmazsa
- Doğrusal ağ FPGA kararından uzunsa: giriş nicemleme (bölme, float -> int) beklenenden pahalı; yalnız giriş
  aşaması ayrıca ölçülür ve 1/std çarpımıyla (bit eşitliği yeniden doğrulanarak) denenir.
- Tamsayı MAC başına 6 ns'den fazlaysa: derleyici iç döngüyü kötü üretmiş; -O3 ve derleme çıktısı incelenir.
