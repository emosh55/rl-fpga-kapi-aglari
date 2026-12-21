# hls4ml IP'leri kartta: ön kayıtlı tahmin (2026-11-23, kart koşusundan önce)

Bu dosya kart koşusundan ve laptoptaki benzetimden önce yazıldı, koşudan sonra değiştirilmeyecek. Sonuçlar
docs/hk_sonuc.md'ye yazılacak. Sentez tahmini ve sonucu ayrı: docs/hls4ml_tahmin.md, docs/hls4ml_sonuc.md.

## Soru
hls4ml ile FPGA'ya konan klasik ağ, gözlemden eyleme kararda ARM'daki aynı ağdan ve ARM'daki en hızlı doğrusal
politikadan hızlı mı? Kapı ağlarıyla aynı ölçüm (M2/M3) ve aynı kayıt haritası mantığı.

## Kurulum
- Dört IP, tek bitstream (hw/h3_hk.tcl, proje C:/fpga/h3_hk, platform arty_hk):
  - CartPole lin b4 (W=1) @0x43C0_0000;
  - Acrobot lin b4 (W=2) @0x43C1_0000;
  - LunarLander lin b4 (W=2) @0x43C2_0000;
  - LunarLander 32 b8 MLP (W=2) @0x43C3_0000.
- Çekirdekler gen/hls4ml_cevir.py --proje auto (üst modül adları ayrı: hk_cp_lin4 ...), C benzetiminde 4/4 bit bit
  doğru. AXI-Lite kabuğu gen/gen_hk.py (Verilog):
  - giriş ARM'da nicemlenip int8 olarak paketleniyor, kelime k'nın baytı j = q_(4k+j);
  - argmax kabukta, 0x10 tek okuma;
  - puanlar 0x18-0x24, ham ap_fixed<32,16>.
- Bulut denetimi (gen/check_hk.py):
  - 4 kabuk, aynı hesabı yapan davranışsal sahte çekirdekle iverilog'da 200 altın vektörde 0 hata;
  - negatif deneme: argmax'ı işaretsiz yapınca 46 hata, gizli katmanda +1 yapınca 1 hata (ikisi de KALDI);
  - qemu-arm'da ARM paketlemesi = Python kelimeleri, klasik C ve NEON altın eylemlerde 0 hata.
- Laptopta, bitstream'den önce: gerçek HLS çekirdeğiyle xsim benzetimi (h3_hk.tcl'in 1. adımı).
- Kart programı sw/hk_test.c, -O2. Süre: 100'lük grupların medyanı / 100, 1024 rastgele gözlem.

## Tahminler

### Doğruluk
- xsim 4/4 GEÇTİ. Kartta 4 IP'de altın gözlemde paketleme, eylem, puan, ARM ve NEON 0 hata; 10.000 rastgele gözlemde
  FPGA = ARM.
- PL sayacı = HLS gecikmesi + 2-4 çevrim: CartPole ve Acrobot 3-5, LunarLander lin b4 4-6, LunarLander 32 b8 13-15.

### Kaynak ve güvenlik
- Toplam LUT 9.500-12.000 (cihazın %54-68'i). Çoğu LunarLander 32 b8 (OOC 8678). Yönlendirme sonrası WNS > 0.
- Güvenlik kontrolü GEÇER: güç 1.371 W tabanın en çok 0.3 W üstünde, PL portu yok.

### Süre (ns)
| IP | W | Paketleme | FPGA ağ (hazır kelime) | FPGA karar | ARM aynı ağ (skaler) |
|---|---|---|---|---|---|
| CartPole lin b4 | 1 | 100-250 | 400-450 | 520-690 | 315-350 (eski 331) |
| Acrobot lin b4 | 2 | 150-350 | 610-660 | 780-980 | 615-680 (eski 647) |
| LunarLander lin b4 | 2 | 200-450 | 610-660 | 830-1080 | 850-940 (eski 894) |
| LunarLander 32 b8 | 2 | 200-450 | 610-830 (1-2 okuma) | 830-1270 | 3530-3900 (eski 3718); NEON 1210-1340 (eski 1278) |

- FPGA ağ süresi W=1'de D6 ölçümünden (bir yazma + bir okuma), W=2'de M2'den (630.7 ns).
- LunarLander 32 b8'in hesabı 11 çevrim; sonuç, ilk okuma IP'ye ulaşmadan hazır olmayabilir, ikinci okuma 181 ns ekler.
- Yalnızca ARM, float doğrusal (eski ölçümün %5'i içinde): CartPole 124, Acrobot 456, LunarLander 652 (NEON 533).

### Yön
1. **Doğrusal politikada ARM önde.** Her görevde ARM'daki en hızlı doğrusal karar, aynı görevin hls4ml IP'siyle FPGA
   kararından hızlı. H3 kural 1 hls4ml ile de tutar.
2. **Aynı tamsayı doğrusal ağ:** CartPole ve Acrobot'ta ARM skaler, FPGA kararından hızlı. LunarLander'da ikisi
   birbirinin %15'i içinde.
3. **MLP'de FPGA önde.** LunarLander 32 b8'de FPGA kararı ARM NEON'dan hızlı (oran 1.0-1.6x), skalerden 3-4.5x hızlı.
   Ama bu görev MLP gerektirmiyor (lin b4 yetiyor).
