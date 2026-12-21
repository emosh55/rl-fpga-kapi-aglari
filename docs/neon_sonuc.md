# NEON taban çizgisi: kart sonucu (2026-11-23, Türkiye saatiyle 13:11)

Tahmin bu koşudan önce yazıldı ve değiştirilmedi: docs/neon_tahmin.md (9a3c1a6).
- Program sw/neon_arm.c, platform arty_ps (bitstream yok), -O2.
- Vitis'in GCC 12.2'si NEON satırını (`#pragma GCC target("fpu=neon")`) kabul etti, ek bayrak gerekmedi.
- Ham çıktı results/neon_arm_2026-11-23.csv. Bilgisayardaki ön denetim results/neon_qemu_2026-11-23.txt.
- Süre ölçümü: 100'lük grupların medyanı / 100, 1024 rastgele gözlem.

## Doğruluk (hepsi GEÇTİ)
- **Termometre:** 3 görev x 20.000 zorlayıcı gözlem.
  - NEON = tamsayı termometresi: fark 0.
  - NEON = sözleşme termometresi: denormalsiz gözlemlerde fark 0.
- **Klasik ağlar:** 16 ağın hepsinde 200 altın gözlemde skaler ve NEON 0 hata. 10.000 rastgele gözlemde NEON = skaler, fark 0.

## Süreler (ns)

### Termometre
| Görev | D | Sayım, satır içi | Sayım, çağrı | NEON, çağrı | NEON / sayım çağrı | Önceki sayım ölçümü |
|---|---|---|---|---|---|---|
| CartPole | 4 | 281.4 | 316.2 | 277.0 | 1.14x hızlı | 283.0 |
| Acrobot | 6 | 406.6 | 441.5 | 389.4 | 1.13x hızlı | 408 |
| LunarLander | 8 | 535.0 | 572.0 | 422.8 | 1.35x hızlı | 471.0 |

### Klasik ağlar (gözlemden eyleme)
| Görev | Ağ | MAC | Skaler | NEON | Hız |
|---|---|---|---|---|---|
| CartPole | lin b4 | 8 | 330.8 | 418.2 | 0.79x (yavaş) |
| CartPole | lin b8 | 8 | 333.7 | 413.9 | 0.81x (yavaş) |
| CartPole | lin float | 8 | 124.3 | 279.8 | 0.44x (yavaş) |
| CartPole | 16 b8 | 96 | 1298.7 | 633.9 | 2.05x |
| CartPole | 16x16 b8 | 352 | 3202.7 | 985.9 | 3.25x |
| Acrobot | lin b4 | 18 | 648.7 | 787.4 | 0.82x (yavaş) |
| Acrobot | lin b8 | 18 | 649.5 | 787.4 | 0.82x (yavaş) |
| Acrobot | lin float | 18 | 456.3 | 459.2 | 0.99x |
| Acrobot | 16 b8 | 144 | 2328.6 | 1114.4 | 2.09x |
| Acrobot | 16x16 b8 | 400 | 4286.2 | 1359.8 | 3.15x |
| LunarLander | lin b4 | 32 | 916.2 | 768.9 | 1.19x |
| LunarLander | lin b8 | 32 | 894.7 | 762.7 | 1.17x |
| LunarLander | lin float | 32 | 647.2 | 533.3 | 1.21x |
| LunarLander | 32 b8 | 384 | 3718.5 | 1277.5 | 2.91x |
| LunarLander | 64x64 b8 | 4864 | 33976.7 | 6275.8 | 5.41x |
| LunarLander | 64x64 float | 4864 | 41339.7 | 14848.0 | 2.78x |

NEON tamsayı MLP'lerde iki boyuttan çıkan doğru:

| Görev | ns/MAC | Sabit kısım (ns) |
|---|---|---|
| CartPole | 1.38 | 502 |
| Acrobot | 0.96 | 976 |
| LunarLander | 1.12 | 849 |

## Tahminle karşılaştırma
| Tahmin | Ölçüm | Sonuç |
|---|---|---|
| Kartta doğruluk tam | hepsi 0 fark | TUTTU |
| Skaler klasik süreler eskinin %5'i içinde | 16 ağda -0.7 ile +2.5% | TUTTU |
| Satır içi sayım termometresi eskinin %5'i içinde | CartPole -0.6%, Acrobot -0.3%, LunarLander +13.6% (535.0 / 471.0) | LunarLander'da TUTMADI |
| NEON termometresi 120-250 / 180-350 / 180-350 | 277.0 / 389.4 / 422.8 | TUTMADI (üç görevde de üstünde) |
| D=6 ile D=8 NEON süresi %15 içinde | 389.4 ve 422.8, %8.6 | TUTTU |
| NEON tamsayı MAC eğimi 0.6-1.6 ns/MAC | 0.96-1.38 | TUTTU |
| NEON doğrusal tahmin aralıkları | 9 değerin hepsi üstünde | TUTMADI |
| NEON MLP aralıkları | 16x16 CartPole ve 64x64 b8 içinde; 16 b8, AC 16x16, LL 32 ve 64x64 float üstünde | 2/7 TUTTU |
| Kural: tamsayı doğrusal ve bütün MLP'lerde NEON skalerden hızlı | MLP'ler 2.05-5.41x hızlı; tamsayı doğrusal CartPole ve Acrobot'ta YAVAŞ, LunarLander'da 1.18x hızlı | doğrusalda TUTMADI |
| LunarLander 2x256 karar oranı 1.33-1.38x (hesap) | NEON termometresiyle (1512 + 422.8) / (1050.6 + 422.8) = 1.31x | TUTMADI (biraz altında) |

### Neden tutmadı
- Eğim tuttu ama **NEON yolunun sabit kısmı tahminden çok büyük:** MLP doğrusunda 500-980 ns. Tahmin, bu kısmı birkaç
  on çevrim saymıştı.
- Bu sabit kısım küçük ağlarda kazancı siliyor. Doğrusal politikalarda NEON skalerden yavaş ya da ona eşit çıktı.
- Sebebi ölçülmedi. Olası nedenler:
  - Cortex-A9'da NEON'un belleğe yazdığını ARM çekirdeğinin hemen okuması (argmax, katman çıkışları) uzun bekleme yaratıyor.
  - Bölme skaler VFP'de, sonraki adımlar NEON'da; iki birim arasında geçiş maliyeti olabilir.
  - Derleme çıktısıyla doğrulanmadı.
- Bit eşitliğini bozmadan bu sabit kısmı küçültmek kolay değil. NEON'da bölme yok; çarpmaya çevirmek nicemlemeyi değiştirir.
- **LunarLander'da satır içi sayım termometresi** bu programda 535.0 ns, M3'te 471.0 ns ölçülmüştü. Aynı kod, farklı
  program. Fark büyük olasılıkla derleyicinin bu programda farklı satır içi açması ya da yerleşim. Sebebi ölçülmedi.

## Sonuçlara etkisi
1. **ARM eniyilemesi hiçbir sonucun yönünü değiştirmiyor.** Bir hakemin "ARM eniyilenmemiş" itirazının cevabı şu:
   - termometre ve doğrusal politikalar düz C'de zaten sınıra yakın;
   - NEON yalnızca MLP'lerde büyük kazanç veriyor (2-5.4x).
2. **H3 (doğrusal politika ARM'da).** Her görevin en hızlı ARM hâli:

   | Görev | En hızlı doğrusal | Süre (ns) | FPGA gidiş-dönüşü (ns) | FPGA ile oran |
   |---|---|---|---|---|
   | CartPole | skaler float | 124.3 | 631 | 5.1x hızlı |
   | Acrobot | skaler float | 456.3 | 841 | 1.8x hızlı |
   | LunarLander | NEON float | 533.3 | 1051 | 2.0x hızlı |

   - Doğrusal politikanın FPGA gidiş-dönüşünden kısa sürdüğü sonucu (kural 1) aynen geçerli.
   - AXI-Lite'ın mutlak alt sınırının (yaklaşık 393 ns) altında yalnızca CartPole kalıyor.
3. **MLP'ler.** NEON MLP'leri ARM'da 2-5.4 kat hızlandırıyor. LunarLander 64x64 b8 kararı 34.0 µs'den 6.3 µs'ye indi.
   Büyük bir MLP gerektiren bir görevde ARM tarafının bu NEON hâliyle kıyaslanması gerekir. hls4ml IP'leri de bu
   sayılarla karşılaştırılmalı.
4. **H4 (kapı ağları).** Kapı ağının ARM süresi değişmiyor, NEON'a uygun değil (docs/neon_tahmin.md). Termometre
   NEON'la en çok 1.35x kısalıyor. Uçtan uca oranlar yaklaşık aynı kalıyor: LunarLander 2x256 için 1.31x.
