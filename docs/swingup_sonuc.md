# Araba-sarkaç swing-up: yeten en küçük öğrenci (2026-11-23)

GPU makinesinde train/swingup_tarama.sh ile. Sonuçlar commit 5113a18'de.
- Ortam train/swingup.py (CartPoleSwingUp-v0). Fizik HIL'deki CartPole ile aynı.
  - Sarkaç aşağıda başlıyor, açı sınırı yok.
  - Gözlem 5 boyutlu: x, ẋ, cos θ, sin θ, θ̇.
  - Ödül her adımda (1 + cos θ) / 2. Bölüm 500 adım, araba |x| > 2.4'te bitiyor.
- Usta PPO, 2M adım. Test R 445.6, rastgele politika 14.9. Bulut ön denemesi 454.7 idi.
- Kurallar öncekiyle aynı:
  - aynı DAgger bütçesi (4 tur x 20 bölüm, tur başına 5000 adım);
  - seçim kümesi 10000-10099, test kümesi 20000-20099;
  - tau yalnızca seçim kümesiyle seçildi (tohum 0-2 ortalaması), seçilen tau 5 tohumda;
  - geçme = 5 tohumun hepsi test norm ≥ 0.90.
- Ham özet results/swingup_tarama_ozet.txt, seçilen tau results/tau_secimi_swingup.txt.

## Klasik öğrenciler (5 tohum, test norm ortalaması, geçen tohum)
| Ağ | MAC | 8 bit | 4 bit | float |
|---|---|---|---|---|
| doğrusal | 10 | 0.008, 0/5 | 0.023, 0/5 | 0.093, 0/5 |
| 8 gizli | 56 | 0.513, 1/5 | 0.419, 0/5 | 0.977, 5/5 |
| 16 gizli | 112 | **0.9998, 5/5** | 0.354, 0/5 | 1.000, 5/5 |
| 32 gizli | 224 | 1.000, 5/5 | 0.499, 0/5 | 1.000, 5/5 |
| 16x16 | 368 | 1.000, 5/5 | 0.498, 0/5 | 1.000, 5/5 |

## Kapı ağları (K=16 termometre, 80 bit, W=3)
| Ağ | Seçilen tau | Kullanılan kapı | Test norm ort. | En kötü | Geçen |
|---|---|---|---|---|---|
| 2x64 | 2 | 125 | 0.021 | -0.014 | 0/5 |
| 2x128 | 2 | 254 | 0.404 | 0.150 | 0/5 |
| 2x256 | 8 | 504 | 0.322 | 0.045 | 0/5 |
| 2x512 | 8 | 1005 | 0.217 | -0.014 | 0/5 |
| 2x1024 | 16 | 2019 | 0.459 | 0.308 | 0/5 |

- 2x64 ve 2x128'de seçilen tau (2) ızgaranın alt kenarında.
- Çok sayıda koşu yaklaşık -0.014'te kalıyor; bu, rastgele politikanın puanı (araba erken dışarı çıkıyor).
- Diğerleri 0.3-0.56 arasında toplanıyor. Kayıtlı ara sonuçlara göre bu, sarkacı kaldırıp dik tutamayan bir politikayla
  uyumlu; video ya da durum izi ile doğrulanmadı.

## Bulgular
1. **Swing-up doğrusal ile doğrusal olmayanı ayırıyor.** Doğrusal politika her bit genişliğinde kalıyor. Yeten en küçük
   nicemli ağ 16 gizli birimli 8 bit MLP (112 MAC).
2. **Görev hassasiyet istiyor.** 4 bit klasik ağların hiçbiri geçmiyor (en iyisi 0.50). 8 gizli birim float'ta geçiyor
   ama 8 bitte geçmiyor. Önceki üç görevde 4 bit doğrusal politika bile uzmana yetişiyordu.
3. **Kapı ağlarının hiçbiri geçmiyor**, 2x1024'e (2019 kapı) kadar. En iyisi 0.46.
   - Büyüklükle düzenli iyileşme yok (2x128 0.40, 2x512 0.22). Bu, sorunun yalnızca kapasite olmadığını düşündürüyor.
   - Aday nedenler: K=16 termometre boyut başına 17 seviye veriyor (yaklaşık 4 bitlik giriş); 4 bit klasik ağların da
     kalması bu adayla uyumlu. Ya da kapı ağı için DAgger / eğitim bütçesi yetmiyor.
   - Bu ikisini ayırmak için tanı koşusu: train/swingup_tani.sh (aşağıda).
4. **İlk kez kapı ağlarının başaramadığı, küçük bir nicemli MLP'nin başardığı bir görev.** Önceki görevlerde kapı ağı
   hep yeten bir boyuta ulaşıyordu.

## FPGA için anlamı (tahmin, ölçülmedi)
- 16 b8 MLP hls4ml ile yaklaşık 2.700-3.300 LUT eder (CartPole 16 b8: 2617 LUT, 96 MAC; docs/hls4ml_sonuc.md).
- 5 boyut x 8 bit = 40 bit, W=2 kelime: FPGA gidiş-dönüşü yaklaşık 630 ns + ARM'da nicemleme.
- ARM'da 112 MAC: skaler yaklaşık 1.5-2 µs, NEON yaklaşık 0.7-1.0 µs (neon_sonuc.md: CartPole 16 b8 634 ns, Acrobot 16 b8 1114 ns). Kesişim noktasına
  yakın; ölçülmeli.

## Tanı koşusu (train/swingup_tani.sh, b375b82; tohum 0-2, tanı amaçlı, tau yeniden seçilmedi)
Ham özet results/swingup_tani_ozet.txt.

| Soru | Koşu | Test norm ort. | En kötü | Geçen |
|---|---|---|---|---|
| A. Kodlama | float MLP 16 gizli, termometre K=16 girişli | 0.369 | 0.258 | 0/3 |
| | float MLP 64 gizli, K=16 | 0.138 | 0.081 | 0/3 |
| | float MLP 16 gizli, K=64 | 0.736 | 0.626 | 1/3 |
| B. Çözünürlük | kapı 2x256 t8, K=32 / K=64 | 0.156 / 0.304 | -0.009 / 0.019 | 0/3, 0/3 |
| | kapı 2x1024 t16, K=32 / K=64 | 0.152 / 0.432 | 0.075 / 0.272 | 0/3, 0/3 |
| C. Bütçe | kapı 2x1024 t16 K=16, 4 kat adım | 0.394 | 0.150 | 0/3 |

Karşılaştırma: aynı 16 gizli MLP, 8 bit sayısal girişle 0.9998 (5/5); kapı 2x1024 t16 K=16 0.459.

1. **Sorun büyük ölçüde giriş kodlamasında.** Kapı ağıyla aynı termometre bitlerini alan float MLP de kalıyor (0.37).
   K=64 bunu 0.74'e çıkarıyor. 64 gizli birim 16'dan kötü (0.14).
2. **Kapı ağlarında daha çok eşik yardım etmiyor** (K=64'te en iyisi 0.43), 4 kat adım da etmiyor (0.39).
3. **Neden (eşik dosyasından):** eşikler ustanın gezdiği durumların yüzdelikleri, usta da zamanının çoğunu dik
   dururken geçiriyor.
   - cos θ'nın 16 eşiğinin 13'ü 0.98-1.0 arasında; sarkacı kaldırma evresinin tamamında (cos -1 ile 0.98 arası) 2-3 eşik var.
   - x'in 16 eşiğinin 13'ü -1.55 ile -1.52 arasında; usta arabayı orada tutuyor.
   - Yani ağ kaldırma evresini neredeyse göremiyor. Önceki üç görevde durumlar bu kadar yığılmıyordu.
4. Sıradaki deney train/swingup_esik.sh. Aynı K=16, iki farklı eşik yerleşimi:
   - eşit aralıklı (u): her boyutun aralığına eşit dağılmış;
   - karma (m): 8 yüzdelik + 8 eşit aralıklı.

## Eşik yerleşimi deneyi (train/swingup_esik.sh, c5f7f98; tohum 0-2, tanı amaçlı, tau yeniden seçilmedi)
Ham özet results/swingup_esik_ozet.txt. Aynı K=16, üç eşik yerleşimi: yüzdelik (eski), karma (8 yüzdelik + 8 eşit aralıklı),
eşit aralıklı (boyutun aralığına eşit dağılmış).

| Ağ | Yüzdelik | Karma | Eşit aralıklı | Geçen (eşit aralıklı) |
|---|---|---|---|---|
| float MLP 16 gizli, termometre girişli | 0.369 | 0.489 | 0.679 | 0/3 |
| kapı 2x256 t8 | 0.334 | 0.380 | 0.583 | 0/3 |
| kapı 2x1024 t16 | 0.439 | 0.454 | 0.601 | 0/3 |

1. **Eşit aralıklı eşikler her ağı belirgin iyileştiriyor** (0.33-0.44'ten 0.58-0.68'e) ama hiçbiri geçmiyor.
   Yığılma sorunun bir parçasıymış, tamamı değil.
2. Kapı ağları, aynı bitleri alan float MLP'ye yaklaştı (0.58-0.60 ve 0.68). Yani darboğaz hâlâ çoğunlukla girişte, kapı ağında değil.
3. K=16 eşit aralıklı termometre boyut başına 17 seviye, yaklaşık 4 bit. 8 bit sayısal girişli MLP 5/5 geçiyor, 4 bit
   klasik ağların hepsi kalıyordu. Bu, swing-up'ın boyut başına 4 bitten fazla çözünürlük istediği açıklamasıyla uyumlu.
   Hangi boyutun (x, ẋ, cos, sin, θ̇) ince çözünürlük istediği ölçülmedi.

## Çözünürlük deneyi (train/swingup_cozunurluk.sh, 8a79784; tohum 0-2, tanı amaçlı, tau yeniden seçilmedi)
Ham özet results/swingup_cozunurluk_ozet.txt. Hepsi eşit aralıklı eşikler. Boyutlar: 0 x, 1 ẋ, 2 cos θ, 3 sin θ, 4 θ̇.

**A. Termometre üzerinde float MLP (16 gizli), K'ya göre**

| K (yaklaşık bit) | 16 (4) | 32 (5) | 64 (6) | 128 (7) | 256 (8) |
|---|---|---|---|---|---|
| Test norm (ort.) | 0.679 | 0.980 | 0.995 | 0.657 | 0.994 |
| Geçen | 0/3 | 3/3 | 3/3 | 1/3 | 3/3 |

**B. K=128, tek boyut ince (b) ya da tek boyut kaba (h)**, diğerleri K=16:

| Boyut | yalnızca o ince (b) | yalnızca o kaba (h) |
|---|---|---|
| x | 0.614, 0/3 | 0.783, 2/3 |
| ẋ | 0.592, 0/3 | 0.790, 2/3 |
| cos θ | 0.730, 1/3 | 0.841, 2/3 |
| sin θ | 0.709, 0/3 | 0.897, 2/3 |
| θ̇ | **0.956, 2/3** | **0.662, 0/3** |

**C. Kapı ağları, eşit aralıklı K**

| Ağ | K=16 | K=32 | K=64 | K=128 |
|---|---|---|---|---|
| 2x256 t8 | 0.583 | 0.681 | 0.723 | - |
| 2x1024 t16 | 0.601 | 0.740 | 0.823 | 0.771 |

Hiçbir kapı ağı geçmiyor (hepsi 0/3).

1. **Termometre kodlamanın kendisi sorun değil, çözünürlüğü sorun.** Aynı bitleri alan float MLP K=32'de (5 bit) 3/3
   geçiyor, K=64'te 0.995. Swing-up için boyut başına yaklaşık 5-6 bit yetiyor; K=16 (4 bit) yetmiyordu.
2. **İnce çözünürlük isteyen boyut açısal hız (θ̇).** Yalnızca θ̇ ince olunca MLP 0.956 (2/3); yalnızca θ̇ kaba olunca
   diğer dördü ince olsa da 0.662 (0/3). Diğer boyutlarda tek başına incelik az yardım ediyor.
3. **K=128 satırı aykırı** (0.657, bir tohum 0.47). K=64 ve K=256 geçtiği için çözünürlükten değil, eğitimin bu
   ayarda kararsızlığından olması muhtemel; incelenmedi.
4. **Kapı ağları girişi iyileşince ilerliyor ama MLP'ye yetişmiyor:** 2x1024'te K=16'dan K=64'e 0.60 → 0.82; aynı
   bitlerde MLP 0.995. Artık darboğaz kapı ağının kendisinde (tau, derinlik, genişlik ya da eğitim). tau bu deneylerde
   K=16 yüzdelikte seçilen değerdi, yeni K için yeniden seçilmedi.
5. Sıradaki deney train/swingup_kapi.sh: K=64u'da tau (4-64), derinlik (3x1024, 4x1024), genişlik (2x2048),
   4 kat eğitim ve yalnızca θ̇ ince giriş (K=128b4).

## Kapı ağı deneyi (train/swingup_kapi.sh, 4541d4c; K=64 eşit aralıklı, W=10, tohum 0-2)
Ham özet results/swingup_kapi_ozet.txt.

| Ne değişti | Ağ | Test norm ort. | En kötü | Geçen |
|---|---|---|---|---|
| tau | 2x1024 tau 4 / 8 / 16 / 32 / 64 | 0.594 / **0.871** / 0.823 / 0.663 / 0.605 | 0.34 / 0.84 / 0.78 / 0.60 / 0.60 | 0/3 hepsi |
| derinlik | 3x1024 tau 16 | **0.981** | 0.950 | **3/3** |
| derinlik | 3x1024 tau 32 | 0.822 | 0.724 | 0/3 |
| derinlik | 4x1024 tau 16 / 32 | **0.975 / 0.955** | 0.932 / 0.914 | **3/3 / 3/3** |
| genişlik | 2x2048 tau 16 / 32 | 0.831 / 0.850 | 0.75 / 0.81 | 1/3 / 0/3 |
| 4 kat eğitim | 2x1024 tau 16, 20000 adım | 0.888 | 0.867 | 1/3 |
| yalnızca θ̇ ince | 2x1024 tau 16, K=128b4 | 0.852 | 0.780 | 1/3 |

1. **İki katmanla geçilemiyor.** En iyi tau (8) ile 2x1024 0.87; genişliği iki katına çıkarmak (2x2048), eğitimi dört
   katına çıkarmak ya da açısal hızı inceltmek 0.85-0.89'da kalıyor.
2. **Derinlik yetiyor.** Aynı genişlikte üç ya da dört katman 3/3 geçiyor (3x1024 tau 16 0.981). Darboğaz kapasite
   değil, iki katmanlı ağın ifade ettiği işlev biçimi.
3. Özetteki "4 kat eğitim: yok" satırı yanlıştı: dosya adları `_s<tohum>_st20000` biçiminde, özet `_st20000_s<tohum>`
   arıyordu. Değerler yukarıda dosyalardan elle okundu.

## En küçük derin ağ (train/swingup_derin.sh, 9d78f20; tau seçim kümesiyle, seçilene 5 tohum)
Ham özet results/swingup_derin_ozet.txt, seçilen tau results/tau_secimi_swingup_derin.txt (hepsinde tau 8 seçildi;
aday 8 ve 16, tohum 0-2'nin seçim ortalaması).

| Ağ | Kullanılan kapı (ort.) | Test norm ort. | En kötü | Geçen |
|---|---|---|---|---|
| 3x256 | 756 | 0.777 | 0.700 | 0/5 |
| 4x256 | 998 | 0.785 | 0.736 | 0/5 |
| 3x512 | 1510 | 0.870 | 0.686 | 3/5 |
| **4x512** | **1996** | **0.988** | **0.960** | **5/5** |
| 3x1024 | 2982 | 0.963 | 0.834 | 4/5 |

1. **Yeten en küçük kapı ağı 4x512, ortalama 1996 kullanılan kapı.** CartPole dengede tutmada yeten en küçük ağ 63
   kapıydı; swing-up yaklaşık 30 kat büyük ağ istiyor. Aynı görevde 16 nöronlu 8 bit MLP (112 MAC) 5/5 geçiyor.
2. 3x1024'ün seçilen tau'su 8 (seçim ort. 0.9985, tau 16 için 0.988). Tau 8 ile bir tohum 0.834'te kaldı (4/5); swingup_kapi
   koşusundaki tau 16'nın üç tohumu 3/3 geçmişti. Kural seçim kümesine göre olduğu için 4/5 olarak raporlanır.
3. 4x512'de tau 16 belirgin kötü (tohum 0-2: 0.82, 0.84, 0.99), yani bu ağ da tau'ya duyarlı.
4. FPGA açısından (tahmin, ölçülmedi): 1996 kapı, ARM'da ölçülen kapı başına 2,7-3,2 ns ile yaklaşık 5,4-6,4 µs eder.
   PL'de karar birkaç çevrim sürer (2 katmanlı IP'lerde 4 çevrim = 40 ns; 4 katmanda katman başına yaklaşık bir çevrim
   daha beklenir). Kapı ağı yolunda swing-up, FPGA'nın açık ara önde olduğu ilk görev olur. Ama aynı görevi ARM'da
   112 MAC'lık 8 bit MLP de çözüyor (ölçülen 6,8-7,7 ns/MAC skaler, NEON ile ~1 ns/MAC: yaklaşık 0,2-1 µs).

C kodu denetimi (bulut, 2026-11-26): swingup_kapi ve swingup_derin koşularının 76 K64u kapı ağı için gen/check_c.py
çalıştırıldı. Her ağda 1000 altın vektör ve 2064 gözlemle policy_from_obs (termometre dahil) 0 hata, sonuç GECTI.
