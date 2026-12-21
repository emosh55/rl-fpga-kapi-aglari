# hls4ml klasik ağ IP'leri: sentez sonucu (2026-11-23)

Tahmin koşudan önce yazıldı ve değiştirilmedi: docs/hls4ml_tahmin.md (706a70d).
- Laptopta Vitis HLS 2024.1 C sentezi `hls_hepsi.bat`, 12 ağın hepsi tamam. 14:41-14:53 TR saati, toplam 12 dakika;
  ll_64x64 5 dakika.
- Ardından Vivado 2024.1 OOC sentezi `hw/hls_ooc.tcl`, 15:09-15:26 TR saati. Ayarlar kapı ağı tablosuyla aynı:
  xc7z010clg400-1, 100 MHz.
- Ham veri `results/hls_kaynak_2026-11-23.csv`, Vivado günlüğündeki satırlardan alındı. HLS'in kendi LUT/FF tahmini
  günlüğe yazılmadığı için yok; sentez sonrası sayılar Vivado'nun.
- **Bu sayılar çekirdeğe ait.** AXI-Lite kabuğu ve argmax yok. Kapı ağı IP'lerinde bunlar vardı (yaklaşık 100 LUT).
- Doğruluk bulutta denetlendi: 12 ağda hls4ml C benzetimi = tamsayı başvurusu, 10.000 gözlemde puan farkı 0.
  RTL benzetimi (cosim) yapılmadı. Kartta denetlenecek.

## Tablo

Gecikme HLS raporundan alındı (10 ns çevrim); II, yeni bir gözlemin kaç çevrimde bir kabul edildiğini söylüyor.
LUT %, cihazdaki 17.600 LUT'a göre.

| Ağ | Sıfırdan farklı MAC | LUT | FF | DSP | LUT / MAC | LUT % | Gecikme (çevrim) | II | WNS (ns) |
|---|---|---|---|---|---|---|---|---|---|
| CartPole lin b4 | 7 | 86 | 77 | 0 | 12.3 | 0.5 | 1 | 1 | 6.486 |
| CartPole lin b8 | 8 | 292 | 149 | 0 | 36.5 | 1.7 | 2 | 1 | 3.951 |
| Acrobot lin b4 | 8 | 112 | 64 | 0 | 14.0 | 0.6 | 1 | 1 | 5.069 |
| Acrobot lin b8 | 17 | 378 | 226 | 0 | 22.2 | 2.1 | 2 | 1 | 4.577 |
| LunarLander lin b4 | 20 | 293 | 180 | 0 | 14.7 | 1.7 | 2 | 1 | 3.218 |
| LunarLander lin b8 | 32 | 723 | 649 | 0 | 22.6 | 4.1 | 4 | 1 | 4.340 |
| CartPole 16 b8 | 95 | 2617 | 1532 | 0 | 27.5 | 14.9 | 8 | 1 | 3.532 |
| Acrobot 16 b8 | 139 | 3662 | 2486 | 0 | 26.3 | 20.8 | 10 | 1 | 3.765 |
| CartPole 16x16 b8 | 347 | 8159 | 4715 | 1 | 23.5 | 46.4 | 15 | 1 | 1.753 |
| LunarLander 32 b8 | 379 | 8678 | 5371 | 0 | 22.9 | 49.3 | 11 | 1 | 3.026 |
| Acrobot 16x16 b8 | 399 | 10114 | 5491 | 0 | 25.3 | 57.5 | 13 | 1 | 2.912 |
| LunarLander 64x64 b8 | 4660 | 74789 | 46557 | 0 | 16.0 | 424.9 | 21 | 1 | 1.092 |

## Tahminle karşılaştırma
| Tahmin | Ölçüm | Sonuç |
|---|---|---|
| Vitis HLS 11 ağda tamamlar | 12 ağın hepsi tamamlandı | TUTTU |
| Hepsinde II = 1 | 12/12 II = 1 | TUTTU |
| Sentezlenen her ağda WNS > 0 | en küçüğü +1.092 ns (ll_64x64) | TUTTU |
| ll_64x64 > 30 dk sürer ya da sığmaz | 5 dk sürdü, 74.789 LUT: cihazın 4.25 katı, sığmaz | TUTTU (ikinci kol) |
| 12 LUT aralığı | 12'sinin hepsi aralık içinde | TUTTU |
| b4 ağlarda DSP 0 | 0 | TUTTU |
| Gecikme: doğrusal 1-3, tek gizli 2-5, iki gizli 3-7 çevrim | doğrusal 1-4, tek gizli 8-11, iki gizli 13-21 | TUTMADI (LunarLander lin b8 ve bütün MLP'ler üstünde) |
| Hesaplama süresi 10-70 ns, karar süresinde ihmal edilir | sığan ağlarda 10-150 ns | TUTMADI (MLP'lerde aralık üstünde) |
| Kural: b4'te MAC başına 3-15 LUT, b8'de 7-35 | b4 12.3-14.7; b8 16.0-36.5 (CartPole lin b8 36.5) | b8'de bir ağda biraz üstünde |
| CartPole ve Acrobot: lin b4 çekirdeği kapı ağı çekirdeğinin 3 katı içinde | 86 / yaklaşık 60 (1.4x); 112 / yaklaşık 64 (1.75x) | TUTTU |
| LunarLander: lin b4 çekirdeği kapı ağı çekirdeğinden küçük | 293 / yaklaşık 490 | TUTTU |

Kapı ağı çekirdeği = OOC LUT eksi doğrunun sabit kısmı (docs/ooc_sonuc.md: CartPole 156 - 96, Acrobot 192 - 128,
LunarLander 581 - 90). Bu bir yaklaşım; kabuğu çıkarılmış kapı ağı ayrıca sentezlenmedi.

### Gecikme neden tutmadı
- Vitis HLS her MAC zincirini daha çok aşamaya bölmüş. Hedef saat 10 ns, ama hls4ml'in varsayılan saat belirsizliği %27,
  yani zamanlayıcının hedefi yaklaşık 7.3 ns. Bu, aşama sayısını artırıyor. Sebebi raporlarla doğrulanmadı.
- Sonuca etkisi küçük. Sığan en büyük MLP'de gecikme 150 ns, FPGA gidiş-dönüşünün (W=1-2, yaklaşık 420-630 ns) dörtte
  biri. Doğrusal ağlarda 10-40 ns.

## Bulgular
1. **Doğrusal politika FPGA'da da çok ucuz.** Üç görevin yeten en küçük klasik ağı (lin b4), cihazın %0.5-1.7'si
   (86 / 112 / 293 LUT) ve 1-2 çevrim.
2. **Kapı ağı, klasik doğrusal politikaya kaynakta üstünlük sağlamıyor.**
   - CartPole ve Acrobot'ta yeten en küçük kapı ağı ile lin b4 aynı mertebede.
   - LunarLander'da lin b4 daha küçük: 293 ve yaklaşık 490 LUT.
   - Kapı ağının kaynak üstünlüğü yalnızca MLP'ye karşı. Örnek, LunarLander 32 b8 MLP 8678 LUT, aynı görevin yeten en
     küçük kapı ağı 581 LUT (kabuk dahil), 15 kat az. Ama bu görevler MLP gerektirmiyor.
3. **Nicemli MLP'ler bu cihaza zor sığıyor.**
   - ReuseFactor 1 ile MAC başına 22-28 LUT (b8).
   - Sığan en büyük ağlar 352-400 MAC, cihazın %46-58'i.
   - LunarLander 64x64 b8 sığmıyor: 74.789 LUT, cihazın 4.25 katı. Sığması için ReuseFactor en az 5 gerekir; II ve
     gecikme de o oranda uzar. Denenmedi.
   - Karşılaştırma: 2x1024 kapı ağı (yaklaşık 2000 kapı) 1781-1862 LUT, cihazın %10'u.
4. **Hesaplama süresi her yerde gidiş-dönüşün altında.** Kapı ağı 4 çevrim, hls4ml 1-21 çevrim. Karar süresini yine
   AXI-Lite belirliyor, H3/H4 sonuçları değişmiyor.

## Sonraki adım (kart)
- Portlar (günlükteki PORT satırları):
  - giriş tek geniş port `input_1`: 32 / 48 / 64 bit, `input_1_ap_vld` ile;
  - çıkış her eylem için 32 bitlik `layerN_out_i` ve `_ap_vld`;
  - denetim `ap_start / ap_done / ap_idle / ap_ready`.
- Aynı kayıt haritasıyla bir AXI-Lite kabuğu yazılacak (giriş kelimeleri, başlat, argmax ile eylem, puanlar).
- Karta konacak IP'ler: üç görevin lin b4'ü ve isteğe bağlı bir MLP (örnek CartPole 16 b8).
- Tahmin edilen karar süresi: giriş paketlenince W = 1 / 2 / 2, gidiş-dönüş yaklaşık 420 / 630 / 630 ns. ARM'daki
  nicemleme bunun üstüne ekleniyor. ARM'daki en hızlı doğrusal kararı (124 / 456 / 533 ns) geçmesi beklenmiyor
  (docs/hls4ml_tahmin.md).
