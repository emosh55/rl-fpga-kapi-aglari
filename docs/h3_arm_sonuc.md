# H3 kart sonucu: klasik öğrenci ağları ARM'da (2026-11-20, Türkiye saatiyle 21 Kasım 00:35)

Tahmin bu koşudan önce yazıldı ve değiştirilmedi: docs/h3_arm_tahmin.md (5ec6059).
Program sw/klasik_arm.c, platform arty_ps (bitstream yok), -O2 (gcc 12.2, cortex-a9, vfpv3, hard-float, uyarı yok).
Ham çıktı: results/klasik_arm_2026-11-20.csv. Süre gözlemden eyleme kadar ölçüldü: giriş ölçekleme, nicemleme, ağ ve argmax.
Her değer 100'lük grupların medyanının 100'e bölünmüşü; 1024 rastgele gözlem kullanıldı.

## Doğruluk
16 ağın hepsinde 200 altın gözlemde eylem hatası 0 (GEÇTİ). Bilgisayarda ayrıca 50.000 gözlem x 16 ağ 0 hata verdi.
C kodu kapalı döngüde eğitimdeki test_R'yi birebir verdi (gen/check_klasik_c.py --oyun).

## Süreler (ns)
| Görev | lin b4 | lin b8 | lin float | küçük MLP b8 | büyük MLP b8 | FPGA gidiş-dönüşü (kapı ağı, yalnız ağ) |
|---|---|---|---|---|---|---|
| CartPole (D=4, 8 MAC) | 331.2 | 333.6 | 124.3 | 1298.2 (16, 96 MAC) | 3203.4 (16x16, 352 MAC) | 630.7 (M2) |
| Acrobot (D=6, 18 MAC) | 646.8 | 647.6 | 457.8 | 2310.7 (16, 144 MAC) | 4283.3 (16x16, 400 MAC) | 840.7 (M2) |
| LunarLander (D=8, 32 MAC) | 894.2 | 886.8 | 651.8 | 3700.1 (32, 384 MAC) | 34069.0 (64x64, 4864 MAC) | 1050.6 (M3) |

LunarLander 64x64 float: 41332.7 ns.

## Tahminle karşılaştırma
| Tahmin | Ölçülen | Tuttu mu |
|---|---|---|
| Kural 1: doğrusal karar < aynı görevin FPGA gidiş-dönüşü | CartPole 331/124 < 631, Acrobot 647/458 < 841, LunarLander 894/652 < 1051 | **TUTTU** (3 görev, tamsayı ve float) |
| Kural 2a: b4 ile b8 farkı < %15 | %0.3-0.8 | TUTTU |
| Kural 2b: float doğrusal, tamsayının %60-140'ı | Acrobot %71, LunarLander %73, CartPole %38 | CartPole'da TUTMADI (float daha hızlı) |
| Kural 3: tamsayı MLP 3-6 ns/MAC | 6.8-7.7 ns/MAC (eğimler: CP 7.44, AC 7.71, LL 6.78) | TUTMADI |
| Kural 3: float MLP 5-18 ns/MAC | 8.4 ns/MAC (LL 64x64) | TUTTU |
| Aralık: CartPole lin 150-350 | b4 331, b8 334 içinde; float 124 altında | kısmen |
| Aralık: Acrobot lin 200-450 | 647 / 648 / 458 | TUTMADI (üstünde) |
| Aralık: LunarLander lin 250-650 | 894 / 887 / 652 | TUTMADI (üstünde) |
| Aralık: MLP'ler (64x64 float hariç) | hepsi üst sınırın üstünde | TUTMADI |
| Aralık: LunarLander 64x64 float 25-90 µs | 41.3 µs | TUTTU |

Neden tutmadı:
1. **Tamsayı giriş nicemlemesi pahalı.** Aynı görevde tamsayı doğrusalla float doğrusal arasındaki fark 207 / 189 / 242 ns,
   boyut başına 30-52 ns ediyor. Tamsayı yolu her boyutta üç float karşılaştırma (iki sınır, bir floor düzeltmesi) ve iki tür
   dönüşümü yapıyor. Muhtemel sebep: Cortex-A9'da her float karşılaştırmasının bayrağı ARM çekirdeğine VMRS ile taşınıyor ve
   bu boru hattını bekletiyor (derleme çıktısıyla doğrulanmadı). Tahminde bu maliyeti, bölmeyi baskın sanarak düşük tuttum.
2. **Tamsayı MAC yavaş.** 650 MHz'de MAC başına yaklaşık 4.5-5 çevrim. İç döngü int8 ağırlık ile int32 aktivasyonu tek tek
   çarpıyor, NEON kullanılmıyor (-mfpu=vfpv3). Not: tahmin dosyası CPU'yu 667 MHz yazdı; D5 değeri 650 MHz.

Her iki neden de ARM tarafının henüz eniyilenmediği anlamına geliyor (dalsız nicemleme, NEON ile int8/int16 MAC).
Eniyilenmiş ARM kodu yalnızca daha hızlı olabilir. Bu yüzden aşağıdaki sonuç ARM'ın lehine değil, FPGA'nın lehine bir alt sınır.

## Sonuç
- Üç görevde de uzmana yetişen en küçük klasik politika (4 bit doğrusal: 8 / 18 / 32 MAC; test norm 1.0 / 0.974 / 0.994,
  tohum 0) ARM'da, FPGA'ya yalnızca gidip gelmekten (yazma + geçerli okuma, termometre hariç) daha kısa sürede karar veriyor:
  1.91x / 1.30x / 1.18x. Float doğrusal politikada bu oran 5.07x / 1.84x / 1.61x.
  Yani bu görevlerin kapı ağı IP'leri, PL'deki ağ ne kadar hızlı olursa olsun, ARM'daki doğrusal politikayı geçemez.
- Düzeltme (tahmin dosyasındaki kural 1 fazla genel yazılmıştı: "hiçbir FPGA hızlandırıcı"): karşılaştırma kapı ağı IP'lerinin
  W=2/3/4 kelimelik gidiş-dönüşüyle yapıldı. AXI-Lite'ta mutlak alt sınır tek yazma + tek okuma, yaklaşık 393 ns (212 + 181, D6).
  CartPole float doğrusal (124 ns) bunun da altında. Acrobot ve LunarLander'da ise doğrusal politika bu mutlak sınırın üstünde.
  Girişi ARM'da nicemleyip 1-2 kelimeye sıkıştıran bir klasik ağ IP'si (ör. hls4ml) bu yüzden yaklaşabilir; ama nicemleme
  ARM'da kalır (boyut başına 30-50 ns). Kesin cevap için böyle bir IP kartta ölçülmeli (H3 2. adım).
- LunarLander'da yeten en küçük kapı ağı (2x256 t8, 503 kapı) FPGA'da sayım termometresiyle 1562.2 ns'de karar veriyor (M3).
  Bu, ARM'daki 4 bit doğrusal politikadan 1.75x, float doğrusaldan 2.40x yavaş. Aynı kapı ağının ARM'daki kararı (2050.3 ns)
  ise 2.29x ve 3.15x yavaş. M3'teki "FPGA 1.31x önde" sonucu yalnızca kapı ağları arasında geçerli.
- CartPole ve Acrobot'ta kapı ağlarının sayım termometreli kararı aynı gece ölçüldü (docs/termo_sonuc.md). Yeten en küçük kapı
  ağının ARM kararı CartPole'da 457.0 ns (2x32 t3), Acrobot'ta 594.9 ns (2x48 t3); FPGA kararı 900.2 / 1224.0 ns.
  Üç görevin birlikte tablosu o dosyada.

## Açık
- Çerçeve kararı: kapı ağlarını klasik politikalara karşı nasıl konumlandıracağız. Bu ölçüm, kararın kart verisini sağlıyor.
- İstenirse ARM eniyilemesi: dalsız nicemleme ve NEON. Bit eşitliği yeniden doğrulanmalı. Sonucu değiştirmez, yalnızca güçlendirir.
- hls4ml ile aynı klasik ağların FPGA'daki LUT ve süresi (H3 2. adım). AXI gidiş-dönüşü burada da aynı alt sınırı koyar.
