# OOC kaynak tablosu: 21 kapı ağı IP'si (2026-11-23)

Kurulum:
- Betik `hw/sentez_ooc.tcl` (bb55b0c). Vivado 2024.1, parça xc7z010clg400-1, saat 100 MHz, varsayılan sentez ayarları.
- Her IP tek başına out-of-context sentezlendi. Yerleştirme ve yönlendirme yapılmadı, bitstream yok.
- 21 IP, tohum 0 ağlarından üretildi. Tau seçim kümesiyle seçildi. Hepsi GHDL ile 1000 vektörde 0 hata verdi.
- Koşu laptopta 11:40-12:06 (TR saati) arasında yapıldı, yaklaşık 26 dakika sürdü.
- Ham veri `results/ooc_kaynak_2026-11-23.csv`, Vivado günlüğündeki satırlardan alındı. LUTRAM günlüğe yazılmadığı için o
  sütun boş. "Slice LUTs" bellek olarak kullanılan LUT'ları da saydığı için LUT toplamları eksiksiz.
- Tablo `analysis/ooc_tablo.py` ile üretildi: kullanılan kapı, W ve 5 tohumluk test puanı aynı ağ dosyalarından geliyor.

## Tablo

Kullanılan kapı: çıkıştan geriye doğru gerçekten kullanılan kapılar / toplam kapı. LUT %, cihazdaki 17.600 LUT'a göre.

| Görev | Ağ | W | Kullanılan kapı | LUT | FF | WNS (ns) | LUT/kapı | LUT % | Test norm (5 tohum ort.) | ≥ 0.90 |
|---|---|---|---|---|---|---|---|---|---|---|
| CartPole | 2x32 t3 | 2 | 63 / 64 | 156 | 241 | 5.880 | 2.48 | 0.9 | 0.999 | 5/5 |
| CartPole | 2x64 t3 | 2 | 122 / 128 | 192 | 272 | 4.190 | 1.57 | 1.1 | 0.997 | 5/5 |
| CartPole | 2x128 t8 (M2 IP'si) | 2 | 245 / 256 | 303 | 344 | 4.190 | 1.24 | 1.7 | 0.966 | 5/5 |
| CartPole | 2x128 t2 | 2 | 248 / 256 | 306 | 349 | 4.190 | 1.23 | 1.7 | 0.998 | 5/5 |
| CartPole | 2x512 t8 | 2 | 996 / 1024 | 959 | 757 | 4.121 | 0.96 | 5.4 | 0.980 | 5/5 |
| CartPole | 2x1024 t23 | 2 | 1980 / 2048 | 1781 | 1251 | 2.402 | 0.90 | 10.1 | 0.993 | 5/5 |
| Acrobot | 2x48 t3 | 3 | 92 / 96 | 192 | 286 | 5.424 | 2.09 | 1.1 | 0.973 | 5/5 |
| Acrobot | 2x64 t2 | 3 | 126 / 130 | 230 | 316 | 4.972 | 1.83 | 1.3 | 0.978 | 5/5 |
| Acrobot | 2x128 t2 | 3 | 252 / 257 | 358 | 402 | 3.972 | 1.42 | 2.0 | 0.993 | 5/5 |
| Acrobot | 2x128 t8 (M2 IP'si) | 3 | 252 / 257 | 305 | 371 | 3.975 | 1.21 | 1.7 | 0.950 | 1/1 |
| Acrobot | 2x512 t6 | 3 | 1008 / 1025 | 1016 | 831 | 4.108 | 1.01 | 5.8 | 0.994 | 5/5 |
| Acrobot | 2x1024 t18 | 3 | 2011 / 2050 | 1778 | 1302 | 3.046 | 0.88 | 10.1 | 0.996 | 5/5 |
| LunarLander | 2x64 t4 | 4 | 125 / 128 | 248 | 365 | 3.176 | 1.98 | 1.4 | 0.702 | 0/5 |
| LunarLander | 2x128 t4 | 4 | 250 / 256 | 335 | 438 | 2.025 | 1.34 | 1.9 | 0.854 | 0/5 |
| LunarLander | 3x128 t6 | 4 | 367 / 384 | 350 | 436 | 2.025 | 0.95 | 2.0 | 0.904 | 4/5 |
| LunarLander | 2x192 t8 | 4 | 378 / 384 | 473 | 520 | 1.121 | 1.25 | 2.7 | 0.929 | 4/5 |
| LunarLander | 2x256 t8 (M3 IP'si) | 4 | 503 / 512 | 581 | 585 | 1.119 | 1.16 | 3.3 | 0.934 | 5/5 |
| LunarLander | 3x192 t4 | 4 | 560 / 576 | 504 | 523 | 1.119 | 0.90 | 2.9 | 0.980 | 5/5 |
| LunarLander | 3x256 t8 | 4 | 745 / 768 | 624 | 593 | 1.119 | 0.84 | 3.5 | 0.960 | 5/5 |
| LunarLander | 2x512 t8 | 4 | 1005 / 1024 | 1014 | 876 | 1.141 | 1.01 | 5.8 | 0.932 | 4/5 |
| LunarLander | 2x1024 t16 (M3 IP'si) | 4 | 2009 / 2048 | 1862 | 1424 | 1.323 | 0.93 | 10.6 | 0.973 | 5/5 |

Acrobot 2x128 t8, eski kuraldan kalan M2 ağıdır. Yalnızca tohum 0 eğitildi; 5 tohumlu Acrobot 2x128 sonucu t2 satırında.

## Bulgular

1. **LUT, kullanılan kapıyla doğrusal artıyor.** Görev başına en küçük kareler doğrusu:

   | Görev | LUT | FF | En büyük sapma (LUT) |
   |---|---|---|---|
   | CartPole (6 IP) | 96 + 0.854 × kapı | 214 + 0.528 × kapı | 13 |
   | Acrobot (6 IP) | 128 + 0.832 × kapı | 253 + 0.531 × kapı | 50 |
   | LunarLander (9 IP) | 90 + 0.871 × kapı | 265 + 0.569 × kapı | 116 |

   - Üç görevde eğim neredeyse aynı: kapı başına 0.83-0.87 LUT.
   - Sabit kısım yaklaşık 100 LUT: AXI-Lite kabuğu, puan toplama ve argmax.
   - Kapı başına 1 LUT'un altında kalmasının nedeni: Vivado birden çok 2 girişli kapıyı tek bir 6 girişli LUT'a sığdırıyor,
     geçiş kapıları (A, B, değil A) ise hiç LUT harcamıyor.
   - Küçük ağlarda LUT/kapı yüksek (2x32'de 2.48), çünkü sabit kısım baskın.
2. **FF de doğrusal:** kapı başına 0.53-0.57 FF. Boru hattı son katmanı kayda aldığı için (E1 aşaması) 2 katmanlı bir ağda
   kapıların yarısı FF'ye girer. 3 katmanlı ağlarda son katman toplamın üçte biri, bu yüzden FF daha az (3x192: 523 FF,
   2x256: 585 FF).
3. **OOC sayıları gerçek tasarımı tutuyor.** M3'ün yönlendirilmiş tasarımında gn_ll256 580 LUT, gn_ll1024 1845 LUT
   kullanıyordu. OOC'de 581 ve 1862 çıktı, fark %0.2 ve %0.9.
4. **Sığma sorunu yok.**
   - En büyük IP (2x1024) cihazın LUT'larının %10.6'sı.
   - Yeten en küçük ağlar çok küçük: CartPole 2x32 t3 156 LUT (%0.9), Acrobot 2x48 t3 192 LUT (%1.1), LunarLander 2x256 t8
     581 LUT (%3.3).
   - 1. haftadaki "en büyük ağ XC7Z010'a sığmayabilir" riski kapandı.
   - Doğru, 17.600 LUT'a yaklaşık 20.000 kapıda ulaşıyor. Bu yalnızca bir uzatma, denenmedi; yönlendirme ve zamanlama daha
     önce sınır koyar.
5. **Zamanlama: 21 IP'nin hepsi 100 MHz'i karşılıyor.**
   - WNS 1.12 ile 5.88 ns arasında.
   - Bu, saat gecikmesi ve kayması olmadan yapılan bir sentez tahmini (HD.CLK_SRC uyarısı), yani iyimser. Bütün tasarımın
     yönlendirilmiş WNS'si M2'de +0.92 ns, M3'te +0.70 ns idi. Bu yüzden buradan bir en yüksek frekans çıkarılmıyor.
   - LunarLander ağlarında WNS 192'den 512 genişliğe kadar boyuttan bağımsız olarak yaklaşık 1.12 ns. Kritik yol kapı
     katmanlarında değil, sabit bir kısımda olabilir (W=4 giriş, 4 eylemli argmax). Bu bir tahmin, yol incelenmedi.
6. **Tau alanı değiştirmiyor.** Tau yalnızca eğitimdeki sıcaklık; yapı aynı kaldığı için CartPole 2x128 t2 ve t8 neredeyse
   aynı LUT'u kullanıyor (306 ve 303). Acrobot 2x128'deki fark (358 ve 305), t2 ağının daha çok giriş biti kullanmasından
   geliyor (94 ve 82).

## H4 için anlamı

Bir kapı FPGA'da yaklaşık 0.85 LUT alan harcıyor ama süre eklemiyor. IP kararı ağ boyutundan bağımsız olarak 4 çevrimde
(40 ns) veriyor, toplam süreyi AXI gidiş-dönüşü belirliyor (W=2/3/4 için 631/841/1051 ns). ARM'da ise bir kapı yaklaşık 3 ns
süre ekliyor (2.7-3.2 ns/kapı). Örnek, LunarLander 2x256 t8: FPGA'da 581 LUT ve PL içinde 40 ns, ARM'da 1512 ns.

Bu tabloda olmayanlar: IP başına güç, LUTRAM sütunu, yönlendirme sonrası sayılar. hls4ml IP'leri hazır olunca aynı betikle
aynı tabloya eklenecek.
