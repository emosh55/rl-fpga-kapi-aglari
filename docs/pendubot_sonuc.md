# Pendubot deneme koşusu: sonuç (2026-11-25)

Ön tahmin: docs/pendubot_tahmin.md (koşudan önce yazıldı, değiştirilmedi). Ham çıktı: results/pendubot_deneme_ozet.txt,
results/pendubot_deneme.log (commit 3e88587).

## Kurulum (gerçekleşen)
- Parametreler: double_pendulum 1e8544e, design_C.1/model_1.1 (train/pendubot_param.py en çok kullanılanı seçti).
- Tork sınırı 10 Nm (parametre dosyasının tl1 değeri, ön tahminde böyle yazılmıştı). Aşağıdaki kaynak denetimine bakın.
- Usta: PPO 5M adım, 5,3 dk. R 938,6 (std 1,2), rastgele 17,0, başarı 1,00 (100 test bölümünün hepsinde son 2 s tepede).
  Eşik 0,80 aşıldı, koşu devam etti.

## Tahminler
| Tahmin | Sonuç | Durum |
|---|---|---|
| 1. Doğrusal hiç geçmez, ortalama norm 0,5'in altında | 15 koşunun hiçbiri geçmedi; ortalama 8 bit 0,228, 4 bit 0,156, float 0,185 | TUTTU |
| 2. 64 ve 32x32 float MLP 5/5 geçer | 64: 5/5 (0,992), 32x32: 5/5 (0,9999). 16 float da 5/5 (0,977) | TUTTU |
| 3. 16, 32, 64 nöron 8 bit 5/5 geçmez; 5/5 geçen 8 bit ağ olursa yalnızca 32x32 ya da 64x64 | 8 bit ağların hiçbiri geçmedi; en iyisi 64x64 0,587 (0/5) | TUTTU |
| 4. Kapı ağları (K=64u, 2/3/4x1024) üç tohumda da geçemez | 0,17-0,24, hiçbir koşu geçmedi | TUTTU |

Karar kuralı: tahmin 1 ve 2 tuttu, Pendubot zor görev olarak kabul edildi.

## Bulgu: 8 bit nicemleme
Float MLP 16 nöronda bile geçiyor, aynı ağ 8 bitte 0,26'da kalıyor. CartPole salınımında 16 nöron 8 bit yetmişti. Kaybın
giriş nicemlemesinden mi ağırlık/etkinlik nicemlemesinden mi geldiği train/pendubot_hassasiyet.sh (A) ile ayrıştırılıyor.

## Kaynak denetimi (2026-11-25): bizim kurulum ile yarışma simülasyonu
Depo dosyalarıyla karşılaştırıldı (double_pendulum 1e8544e): leaderboard/pendubot/simulation_v1-v3/sim_parameters.py,
src/python/double_pendulum/model/plant.py, simulation/simulation.py, analysis/leaderboard.py, con_*.py.

| Konu | Yarışma simülasyonu | Bizim kurulum | Sonuç |
|---|---|---|---|
| Parametreler | design_C.1 model_1.0, Ir, b, cf sıfırlanır (simulation_v2); simulation_v3 doğrudan model_1.1; simulation_v1 design_A.0 | design_C.1 model_1.1 | Aynı değerler |
| Hareket denklemleri | plant.py forward_dynamics | train/pendubot.py rhs | 20.000 rastgele durum ve torkta en çok 8,7e-14 göreli fark |
| Entegrasyon | RK4 dt 0,002 s (denetleyici her adımda) | RK4 dt 0,01 s, kontrol 100 Hz | Aşağıda: geçen/kalan değişmiyor |
| Başlangıç | x0 = [0, 0, 0, 0] | U(-0,05, 0,05) | Aşağıda: geçen ağlar x0 = 0'dan da çıkıyor |
| Süre | 10 s | 10 s | Aynı |
| Tork sınırı | 6 Nm (set_torque_limit([6.0, 0.0])) | 10 Nm | **FARK** (aşağıda) |
| Sürtünme, motor ataleti, gürültü, gecikme | 0 | 0 | Aynı |
| Başarı | sondan ikinci örnek 0,9 (l1 + l2) üstünde (get_swingup_time, has_to_stay) | son 2 s boyunca 0,9 (l1 + l2) üstünde | Bizimki daha sıkı |

Yarışmadaki öğrenilmiş denetleyicilerin ayarları (depodaki con_*.py): AR-EAPO 6 Nm; HistorySAC 6 Nm, 50 Hz; EvolSAC
3 Nm, 100 Hz; üçü de LQR'sız. 1. sürümün DQN'i (simulation_v1) farklı robotta (design_A.0), 5 Nm, 9 logaritmik kademe ve
tepede LQR'a geçişle; SAC'ı da tepede LQR'la.

### Tork sınırı farkı
10 Nm, parametre dosyasındaki motor sınırı (tl1); yarışma 6 Nm kullanıyor. Düzeltme: PendubotT6-v0 (6 Nm),
train/pendubot_hassasiyet.sh (B) ile usta + tam öğrenci seti + kapı ağları. 10 Nm sonuçları ön tahminli deneme olarak kalır.
Farkın görevin niteliğini ne kadar değiştirdiği (x0 = 0'dan, 5 x 0,002 alt adımla ölçüldü):
- 10 Nm, 32x32 float öğrenci: ilk kez tepede 0,49 s, öncesinde omuz hızı 3 kez yön değiştiriyor, en büyük |q1'| 20,4 rad/s.
- 6 Nm, bulutta eğitilen deneme ustası (5M adım, R 916,5, 100/100 başarılı): ilk kez tepede 0,56 s, tek geri salınım,
  en büyük |q1'| 15,7 rad/s.
Yani 6 Nm'de de sarkaç bir geri salınımla yarım saniyede tepeye çıkabiliyor; tork farkı görevi belirgin biçimde
zorlaştırmıyor (iki bağlantı yatayken omuzdaki yerçekimi torku g (m1 r1 + m2 (l1 + r2)) = 3,8 Nm, 6 Nm'nin altında). 6 Nm'yi yine de yarışmayla aynı
ayar olduğu için kullanıyoruz.
Not (2026-11-26): raporlanan 6 Nm ustası (GPU makinesi, aşağıda) aynı ayarlarla eğitildiği halde daha yavaş bir yol buldu: x0 = 0'dan
ilk kez 1,44 s'de tepede (R 872,7; bulut deneme ustası 916,5). Yani 6 Nm'de hızlı yol mümkün, ama usta her eğitimde onu
bulmuyor.

### Yarışma ayarlarıyla yeniden oynatma (train/pendubot_yarisma.py, results/pendubot_yarisma.txt)
55 klasik öğrenci (10 Nm), test tohumları 20000-20019, üç oynatma: (a) bizim ortam, (b) 5 x RK4 0,002 alt adım, aynı
başlangıçlar, (c) 5 x 0,002 alt adım, x0 = 0.
- 15 float MLP: (a) ve (b)'de 19-20/20 başarılı, (c)'de hepsi başarılı ve 0,49-0,53 s'de tepede.
- 15 doğrusal politika (a) ve (b)'de 0/20. 8 bit MLP'ler (a) ve (b)'de aynı düzeyde kalıyor, hiçbiri 0,90 eşiğini geçmiyor (en iyisi 64x64 s1
  19/20 ve 17/20, ama 5 tohumun ortalaması 0,59).
- (a) ile (b) arasında başarı sayısı değişen 15 ağın hepsi zaten başarısız/sınırda (8 bit) ağlar; geçen/kalan ayrımı
  hiçbir ağda değişmiyor.
- Yarışmanın başarı ölçütü zayıf: doğrusal politikalar onunla 20 bölümün 0-10'unda "başarılı" sayılıyor, çünkü yalnızca
  sondan ikinci örneğe bakılıyor ve tepeden dönerek geçen sarkaç şans eseri yukarıda olabiliyor. Bu yüzden ana ölçüt
  bizimki (son 2 s tepede), yarışmanınki yanında verilir.

## Hassasiyet ve 6 Nm koşusu (2026-11-26, commit 52968d6)
Script: train/pendubot_hassasiyet.sh. Ham özet: results/pendubot_hassasiyet_ozet.txt, oynatma: results/pendubot_yarisma.txt.

6 Nm ustası (GPU makinesi, 5M adım, 5,2 dk): R 872,7 (std 2,2), rastgele 18,7, 100 test bölümünün hepsinde son 2 s tepede.

### Öğrenciler (5 tohum, test ortalaması, 0,90'ı geçen tohum)
| Ağ | Ağırlık / giriş biti | MAC | 10 Nm | 6 Nm |
|---|---|---|---|---|
| Doğrusal | 8 / 8 | 54 | 0,228, 0/5 | 0,207, 0/5 |
| Doğrusal | float | 54 | 0,185, 0/5 | 0,249, 0/5 |
| 16 | 8 / 8 | 240 | 0,259, 0/5 | 0,470, 0/5 |
| 16 | 16 / 16 | 240 | 0,272, 0/5 | 0,547, 0/5 |
| 16 | float | 240 | 0,977, 5/5 | 0,979, 5/5 |
| 32 | 8 / 8 | 480 | 0,357, 0/5 | 0,688, 1/5 |
| 64 | 8 / 8 | 960 | 0,254, 0/5 | 0,864, 3/5 |
| 64 | float | 960 | 0,992, 5/5 | 0,998, 5/5 |
| 32x32 | 8 / 8 | 1504 | 0,476, 0/5 | 0,902, 3/5 |
| 32x32 | 12 / 12 | 1504 | 0,578, 0/5 | 0,974, 5/5 |
| 32x32 | 16 / 16 | 1504 | 0,624, 0/5 | 0,967, 5/5 |
| 32x32 | float / 8 | 1504 | 0,562, 0/5 | - |
| 32x32 | 8 / 16 | 1504 | 0,542, 0/5 | - |
| 32x32 | float | 1504 | 1,000, 5/5 | 0,984, 5/5 |
| 64x64 | 8 / 8 | 5056 | 0,587, 0/5 | 0,963, 5/5 |

Kapı ağları (K=64 eşit aralıklı, tau 16, 3 tohum), hiçbiri geçmiyor: 10 Nm 2x1024 0,173, 3x1024 0,224, 4x1024 0,237;
6 Nm 0,256, 0,366, 0,399.

1. 10 Nm'de nicemli hiçbir öğrenci geçmiyor, 12 ve 16 bit de. Yalnızca girişi 8 bit yapmak (ağırlık float) da
   0,56'da bırakıyor. Bit sayısı artınca toparlanmadığı için sorun çözünürlük değil (aşağıda). Not: "8 / 16" satırı
   girişi float bırakmıyor; 16 bit giriş de aynı ±4 std aralığında kırpılıyor.
2. 6 Nm'de büyük 8 bit ağlar geçiyor (64x64 5/5, 32x32 3/5, 12/16 bit 32x32 5/5). Küçük ağlar (16, 32) geçmiyor.
3. Doğrusal politika iki torkta da geçmiyor (deneme koşusu tahmini 1 yine tuttu).

### Giriş aralığı: 8 bit kaybının nedeni
Giriş (x - mu) / std olarak ap_fixed<8,3>'e, yani [-4, 4) std aralığına nicemleniyor; mu ve std ustanın gezdiği
durumlardan. 12 ve 16 bitte de tamsayı biti 3, aralık aynı. Usta zamanının çoğunu tepede geçirdiği için std küçük
(10 Nm'de sin q1 std 0,123): aşağıdan salınırken sin q1 = 1 değeri 8,9 std eder ve kırpılır.
- Ölçüm (scratchpad betiği, bizim ortam, 5 test bölümü): 10 Nm'de nicemli öğrencilerde en çok kırpılan giriş boyutu
  adımların %12-55'inde sınırda; ReLU çıkışlarında doyma %0,03'ün altında. 6 Nm ustasının std'leri daha büyük
  (sin q1 0,239), geçen 6 Nm ağlarında kırpma %0-4.
- Nedensel deneme (yeniden eğitim yok): float eğitilmiş öğrencinin girişine yalnızca bir işlem eklendi, 20 test bölümü.

| Ağ (float eğitilmiş) | float | yalnızca ±4 kırpma | yalnızca 1/32 yuvarlama | ikisi (ap_fixed<8,3>) | ap_fixed<8,5> (±16, adım 1/8) |
|---|---|---|---|---|---|
| 10 Nm 32x32, 5 tohum | 1,00 | 0,02-0,53 | 0,99-1,00 | 0,02-0,51 | 0,95-0,97 |
| 10 Nm 16, tohum 0-1 | 0,99 | 0,07-0,28 | 0,99 | 0,07-0,37 | 0,90-0,93 |
| 6 Nm 32x32, 5 tohum | 0,93-1,00 | 0,23-0,70 | 0,95-1,00 | 0,38-0,76 | 0,75-0,97 |
| 6 Nm 16, 5 tohum | 0,93-1,00 | 0,12-0,59 | 0,90-1,00 | 0,12-0,54 | 0,90-0,95 |

Kayıp tamamen kırpmadan geliyor, 1/32 adımlık yuvarlama zararsız. 6 Nm'deki 8 bit ağların 10 Nm'dekilerden iyi olması
da torktan çok bu ustanın std'lerinin büyük olmasından (daha az kırpma). Aynı sorun swing-up'ta termometre
eşiklerinde görülmüştü (docs/swingup_sonuc.md): ustanın durumlarından türetilen ölçek, salınım evresini kapsamıyor.

Düzeltme: train/klasik.py --olcek max, her boyutta std = ustanın durumlarındaki en büyük |x - mu| / 3,5. Tür
ap_fixed<8,3> kalıyor, yani C üreteci ve hls4ml değişmiyor. Bulutta 6 Nm deneme ustasıyla tohum 0: 32x32 8 bit
0,82'den 0,96'ya, ağırlığı float ve girişi 8 bit 16 nöron 0,40'tan 0,84'e çıktı; 16 nöron 8 bit 0,42'de kaldı
(küçük ağda ağırlık nicemlemesi de kaybettiriyor). Tam koşu: train/pendubot_olcek.sh, ön tahmin
docs/pendubot_olcek_tahmin.md.

### Yarışma ayarlarıyla oynatma (20 test tohumu)
- 10 Nm, 90 öğrenci: (a) bizim ortam ile (b) 5 x 0,002 alt adım arasında normalize puanı 0,90'ı geçen/geçmeyen
  değişmiyor. x0 = 0'dan geçen ağların hepsi 0,49-0,53 s'de tepede.
- 6 Nm, 70 öğrenci: üç sınırdaki 8 bit ağda (puan 0,85-0,95) değişiyor, ikisi aşağı biri yukarı (32 s0 0,851 -> 0,913,
  64 s0 0,913 -> 0,888, 64x64 s4 0,923 -> 0,884). Float, 12 ve 16 bit ağlarda değişen yok. x0 = 0'dan geçen ağlar
  1,33-1,62 s'de tepede (bir 8 bit ağ 6,81 s).
- Yarışmanın başarı ölçütü doğrusal politikaları 10 Nm'de 300 bölümün 55'inde, 6 Nm'de 21'inde "başarılı" sayıyor;
  bizim ölçütle 0/300.


## Giriş ölçeği düzeltmesi (2026-11-26, commit 1a78460)
Script: train/pendubot_olcek.sh (`--olcek max`: her boyutta std = ustanın durumlarındaki en büyük |x - mu| / 3,5; tür
ap_fixed<8,3> kalıyor). Ön tahmin: docs/pendubot_olcek_tahmin.md (koşudan önce, 56202f0). Ham özet:
results/pendubot_olcek_ozet.txt. Ustalar ve tohumlar önceki koşularla aynı. Değerler 5 tohumun test ortalaması ve 0,90'ı
geçen tohum sayısı. "std" eski kurulum, "max" yeni.

| Ağ | MAC | 6 Nm std | 6 Nm max | 10 Nm std | 10 Nm max |
|---|---|---|---|---|---|
| Doğrusal, 8 bit | 54 | 0,207, 0/5 | 0,378, 0/5 | 0,228, 0/5 | 0,229, 0/5 |
| 16, 8 bit | 240 | 0,470, 0/5 | 0,794, 2/5 | 0,259, 0/5 | 0,476, 0/5 |
| 32, 8 bit | 480 | 0,688, 1/5 | 0,932, 4/5 | 0,357, 0/5 | 0,646, 2/5 |
| 64, 8 bit | 960 | 0,864, 3/5 | **0,975, 5/5** | 0,254, 0/5 | 0,699, 1/5 |
| 16x16, 8 bit | 496 | - | 0,875, 3/5 | - | 0,735, 2/5 |
| 32x32, 8 bit | 1504 | 0,902, 3/5 | 0,978, 5/5 | 0,476, 0/5 | **0,943, 5/5** |
| 64x64, 8 bit | 5056 | 0,963, 5/5 | 0,987, 5/5 | 0,587, 0/5 | 0,956, 5/5 |
| 32x32, ağırlık 4 bit, giriş 8 bit | 1504 | - | 0,235, 0/5 | - | 0,157, 0/5 |
| 16, ağırlık float, giriş 8 bit | 240 | - | 0,926, 4/5 | - | 0,666, 1/5 |
| 16, ağırlık 8 bit, giriş float | 240 | - | 0,879, 2/5 | - | 0,718, 0/5 |
| 16, float (başvuru) | 240 | 0,979, 5/5 | - | 0,977, 5/5 | - |

### Tahminler
| Tahmin | Sonuç | Durum |
|---|---|---|
| 1. 10 Nm'de 32x32 ya da 64x64 8 bit 5/5 geçer | 32x32 0,943 5/5, 64x64 0,956 5/5 | TUTTU |
| 2. 6 Nm'de 32x32 8 bit 0,902'nin üstüne çıkar, 5/5 | 0,978, 5/5 | TUTTU |
| 3. 16 nöron 8 bit iki torkta da 5/5 geçmez | 6 Nm 2/5, 10 Nm 0/5 | TUTTU |
| 4. Doğrusal iki torkta da 0/5 | 0,378 ve 0,229, ikisi de 0/5 | TUTTU |
| 5. Ağırlığı float, girişi 8 bit 16 nöron iki torkta da ortalama 0,75 üstü | 6 Nm 0,926, 10 Nm 0,666 | TUTMADI (10 Nm) |

Karar kuralı (tahmin 1 ve 2 tuttu): Pendubot'ta 8 bit yetiyor. Deneme koşusundaki kayıp giriş ölçeği hatasıydı,
hassasiyet sınırı değil.

### Bulgular
1. Yeten en küçük 8 bit ağ (5/5): 6 Nm'de 64 nöron (960 MAC), 10 Nm'de 32x32 (1504 MAC). Karşılaştırma: swing-up'ta
   16 nöron 8 bit (112 MAC) yetiyordu. Pendubot, klasik ağlarda da belirgin biçimde daha büyük ağ istiyor.
2. 4 bit ağırlık iki torkta da çöküyor (0,16-0,24), swing-up'taki gibi.
3. 10 Nm'de küçük ağlarda kayıp ölçek düzeltmesinden sonra da sürüyor ve iki kaynaktan geliyor: yalnızca giriş 8 bit
   0,666, yalnızca ağırlık 8 bit 0,718. Büyük ağlar (32x32, 64x64) bu kaybı karşılıyor. Tahmin 5'in tutmaması bundan.
4. Yarışma ayarlarıyla oynatma (yeni 100 ağ, 20 tohum): (a) ile (b) arasında 0,90'ı geçen/geçmeyen hiçbir ağda değişmiyor.
   x0 = 0'dan geçen ağlardan yalnızca biri her torkta tepeye çıkamıyor (10 Nm 32 s2, 6 Nm 16x16 s1; tek bölüm).
   Yarışmanın başarı ölçütü yeni doğrusal politikaları da 10 Nm'de 100 bölümün 22'sinde, 6 Nm'de 20'sinde "başarılı"
   sayıyor; bizim ölçütle 0/100.

### Açık konu: kapı ağlarının termometre aralığı
Kapı ağlarının K=64 eşit aralıklı eşikleri her hız boyutunda ustanın durumlarının %0,5-%99,5 yüzdelik aralığına
yayılıyor (train/esik_duzgun.py). 6 Nm'de omuz hızı eşikleri [-2,4, 11,5] rad/s aralığında, ama ustanın durumları
-12'ye kadar iniyor; dirsek hızı eşikleri [-12,1, 4,6], durumlar +12,8'e çıkıyor. Yani termometre de salınımın bir
yönünü tek bir koda sıkıştırıyor. Bu, öğrencilerdeki ölçek hatasının kapı ağı karşılığı olabilir; tam aralıkla
(en küçükten en büyüğe) eşiklerle yeniden denemek gerekiyor.

## Kapı ağları: termometre aralığı ve çözünürlüğü (2026-11-26, commit 59c884b)
Script: train/pendubot_kapi.sh (6 Nm). Ham özet: results/pendubot_kapi_ozet.txt. "t" = tam aralıklı eşikler
(train/esik_duzgun.py: fiziksel sınırı olmayan boyutta ustanın durumlarının en küçüğünden en büyüğüne), "u" = %0,5-%99,5.

A. Termometre bitleri üzerinde float MLP (64 gizli, 3 tohum): kodlama yetiyor mu?

| Kodlama | Giriş biti | Test ort | En düşük | Geçen |
|---|---|---|---|---|
| K=64u | 384 | 0,696 | 0,552 | 0/3 |
| K=128t | 768 | 0,798 | 0,617 | 1/3 |
| K=256t | 1536 | 0,917 | 0,819 | 2/3 |

Karşılaştırma: aynı MLP 8 bit sayısal girişle (--olcek max) 0,975, 5/5. Termometre ancak boyut başına ~8 bitte
(K=256, tam aralık) yetmeye yaklaşıyor.

B. Kapı ağları (3 tohum, hiçbiri geçmiyor):

| Ağ | Eşik | tau | Test ort | En düşük | Kullanılan kapı |
|---|---|---|---|---|---|
| 2x1024 | 64u | 16 | 0,256 | 0,242 | 2019 |
| 2x1024 | 256t | 16 | 0,327 | 0,293 | 2010 |
| 3x1024 | 64u | 16 | 0,366 | 0,304 | 2985 |
| 3x1024 | 256t | 16 | 0,359 | 0,283 | 2991 |
| 3x1024 | 256t | 8 | 0,440 | 0,333 | 3010 |
| 4x1024 | 64u | 16 | 0,399 | 0,369 | 3954 |
| 4x1024 | 256t | 16 | 0,383 | 0,360 | 3954 |
| 4x1024 | 256t | 8 | 0,418 | 0,343 | 3977 |

1. Kodlama düzelince kapı ağları belirgin biçimde iyileşmiyor (en iyi 0,44). Swing-up'ın tersine burada darboğaz artık
   kodlama değil, ağın kendisi.
2. Eğitim turlarında yumuşak (türevlenebilir) ve ayrık seçim puanları birbirine yakın, yani kayıp ayrıklaştırmadan
   gelmiyor. Eğitim kaybı DAgger verisi büyüdükçe artıyor (3x1024 tau 8 tohum 0: 0,43 -> 0,63): ağ veriyi sığdıramıyor.
3. 4000 kapıya kadar geçen kapı ağı yok; 960 MAC'lık 8 bit MLP 5/5 geçiyor. Büyütme denemesi: train/pendubot_kapi2.sh
   (4x2048, 6x1024, 8x1024, 4x1024 dört kat eğitim; ön tahmin script başlığında).
4. C kodu denetimi (bulut): 15 K=256t kapı ağının hepsinde 1000 altın vektör ve 2256 gözlemle policy_from_obs 0 hata
   (gen/check_c.py, SONUC GECTI). Termometre K=256'da da Python ile birebir.

## Kapı ağlarını büyütme (2026-11-26, commit 352a789)
Script: train/pendubot_kapi2.sh (6 Nm, K=256t, tau 8, 3 tohum). Ham özet: results/pendubot_kapi2_ozet.txt.
Ön tahmin koşudan önce script başlığına yazıldı (32afb1b).

| Ağ | Eğitim adımı (tur başına) | Test ort | En düşük | Geçen | Kullanılan kapı |
|---|---|---|---|---|---|
| 4x1024 | 5000 | 0,418 | 0,343 | 0/3 | 3977 |
| 4x1024 | 20000 | 0,416 | 0,355 | 0/3 | 3953 |
| 6x1024 | 5000 | 0,484 | 0,463 | 0/3 | 5871 |
| 8x1024 | 5000 | 0,404 | 0,373 | 0/3 | 7571 |
| 4x2048 | 5000 | 0,438 | 0,363 | 0/3 | 7972 |

Termometre bitleri üzerinde float MLP (64 gizli) K=512t: 0,962, en düşük 0,930, 3/3.

| Tahmin | Sonuç | Durum |
|---|---|---|
| Hiçbir yapılandırma 3/3 geçmez | hiçbiri tek tohumda bile geçmedi | TUTTU |
| En iyi ortalama 0,70'in altında | en iyi 6x1024, 0,484 | TUTTU |
| K=512t MLP ortalaması 0,92'den düşük olmaz | 0,962 | TUTTU |

1. Kapı ağları 8000 kullanılan kapıya kadar Pendubot'u çözemiyor (en iyi 0,48). Dört kat eğitim etkisiz; derinlik 6'ya
   kadar biraz yardım ediyor, 8 katmanda geri düşüyor; genişliği iki katına çıkarmak (4x2048) yardım etmiyor.
2. Aynı görevi 960 MAC'lık 8 bit MLP 5/5 çözüyor. Kodlama da sınırda: termometre üzerindeki float MLP ancak K=512'de
   (boyut başına 9 bit) 3/3 geçiyor.
3. Sonuç: Pendubot, bu çalışmada kapı ağlarının (bu boyutlar ve bu eğitimle) yetmediği, klasik nicemli MLP'nin yettiği
   görevdir. 8000 kapı XC7Z010'a sığma sınırına yakın olduğu için daha büyük kapı ağı bu kartta zaten anlamlı değil.

## Yarışma dayanıklılık testi (2026-11-26, commit e0ed32c)
Script: train/pendubot_saglam.py (GPU makinesinde train/pendubot_saglam.sh, yalnızca işlemci). Ham özet:
results/pendubot_saglam_ozet.txt, bölüm başına başarılar results/pendubot_saglam/. Ön tahmin koşudan önce kaydedildi
(docs/pendubot_saglam_tahmin.md, f5e2505). Protokol RealAIGym robustness_v2 ile aynı (double_pendulum 1e8544e:
benchmark_controller.py ızgaraları, benchmark.py başarı ölçütü, benchmark_scores.py ve create_leaderboard.py puanı):
model hatası (10 parametre x 21 değer), hız ölçüm gürültüsü (σ 0..0,5, 21 x 10 tekrar), tork gürültüsü (σ 0..1,1 Nm,
21 x 10), tork tepkisi (r 0,1..2,0), gecikme (0..40 ms) ve darbe (50 tekrar); başarı yalnızca son durumda
ε = [0,35, 0,35, 1, 1]; genel puan altı ölçütün ortalaması.

Doğrulama (bulut, results/pendubot_saglam_dogrulama.txt): aynı denetleyiciyle paketin kendi benzetimcisi ve bizim
vektörel benzetim, 270 bölümde (252 rastgelesiz + paketin rastgele akışıyla 18 gürültülü/darbeli) son durumlar
**bit bit aynı**, 100 ve 500 Hz'de. Darbe dizisi üreteci de paketle birebir.

### Sonuç, 100 Hz (eğitim ve kart hızı; 5 tohum ortalaması, usta tek)

| Ağ | MAC | model | hız gürültüsü | tork gürültüsü | tork tepkisi | gecikme | darbe | genel | genel (500 Hz) |
|---|---|---|---|---|---|---|---|---|---|
| usta (PPO) | – | 0,695 | 0,286 | 1,000 | 1,000 | 0,429 | 0,840 | **0,708** | 0,773 |
| float 64 | 960 | 0,677 | 0,305 | 1,000 | 1,000 | 0,448 | 0,768 | 0,700 | 0,687 |
| float 32x32 | 1504 | 0,674 | 0,286 | 1,000 | 0,990 | 0,390 | 0,560 | 0,650 | 0,699 |
| float 16 | 240 | 0,667 | 0,267 | 1,000 | 0,990 | 0,400 | 0,744 | 0,678 | 0,703 |
| 8 bit 64x64 | 5056 | 0,629 | 0,286 | 1,000 | 0,933 | 0,400 | 0,716 | 0,661 | 0,717 |
| 8 bit 32x32 | 1504 | 0,611 | 0,305 | 1,000 | 0,924 | 0,381 | 0,664 | 0,647 | 0,583 |
| **8 bit 64** | 960 | 0,622 | 0,248 | 0,990 | 0,933 | 0,343 | 0,700 | **0,639** | 0,706 |
| 8 bit 32 | 480 | 0,564 | 0,181 | 0,867 | 0,790 | 0,286 | 0,544 | 0,539 | 0,599 |
| 8 bit 16x16 | 496 | 0,437 | 0,171 | 0,724 | 0,686 | 0,295 | 0,504 | 0,470 | 0,461 |
| 8 bit 16 | 240 | 0,341 | 0,114 | 0,410 | 0,505 | 0,200 | 0,396 | 0,328 | 0,394 |
| 8 bit doğrusal | 54 | 0,021 | 0,000 | 0,000 | 0,029 | 0,019 | 0,036 | 0,017 | 0,026 |

Lider tablosu (robustness_v2, genel; sayfadan 2026-11-26): AR-EAPO 0,913, EvolSAC 0,786, History SAC 0,770,
TVLQR 0,767, iLQR MPC 0,674, MC-PILCO 0,614, iLQR Riccati 0,255. Not: sayfanın metni başarıyı "uç nokta 0,45 m'nin
üstünde kalır" diye anlatıyor; 1e8544e kodu son durumu ε ile denetliyor. Biz kodu izledik.

### Tahminler

| Tahmin | Sonuç | Durum |
|---|---|---|
| T1 benzetim paketle en az %95 aynı başarı | 270/270, son durumlar bit bit aynı | TUTTU |
| T2 usta genel 0,40–0,85 | 0,708 | TUTTU |
| T3 geçen 8 bit öğrenciler ustanın en çok 0,10 altında | 64: −0,069, 32x32: −0,061, 64x64: −0,047 | TUTTU |
| T4 aynı boyutta 8 bit ile float farkı ≤ 0,05 (64 ve 32x32) | 32x32: 0,003; 64: 0,061 | TUTMADI (64'te) |
| T5 ustada en zayıf ölçüt gecikme; model ≥ 0,6, tork gürültüsü ≥ 0,7, darbe ≤ 0,9 | en zayıf hız gürültüsü (0,29), gecikme ikinci (0,43); diğer üç koşul tuttu | TUTMADI |
| T6 doğrusal politika her ölçütte < 0,1 | en çok 0,036 | TUTTU |

### Bulgular
1. Usta genel 0,708 (500 Hz'de 0,773) ile lider tablosunda MC-PILCO ve iLQR MPC'nin üstünde, History SAC / TVLQR /
   EvolSAC düzeyinin biraz altında, AR-EAPO'nun (0,913) belirgin altında. Usta dayanıklılık için eğitilmedi.
2. 960 MAC'lık 8 bit öğrenci ustanın dayanıklılık puanının %90'ını koruyor (0,639 / 0,708). Aynı boyuttaki float öğrenci
   ustayla aynı (0,700), yani 0,06'lık kayıp 8 bitten geliyor ve ölçütlere yayılmış (model, tepki, gecikme, darbe).
3. Nominal başarı dayanıklılığı garanti etmiyor: nominalde 0,93 alan 8 bit 32 nöron burada 0,54, 16x16 0,47. Boyut
   dayanıklılıkta nominal puandan daha keskin ayırıyor; 64 nörondan sonra ustanın kendi sınırına dayanıyor.
4. Herkesin zayıf noktası hız ölçüm gürültüsü (usta σ ≤ 0,125 rad/s'de çoğunlukla başarılı, ızgara 0,5'e kadar) ve
   gecikme (usta 16 ms'ye kadar, ızgara 40 ms). Model hatalarında 1. kol parametreleri sorun değil; 2. kolun kütle,
   kütle merkezi ve ataleti yalnızca yaklaşık %−10..+%7,5 aralığında tolere ediliyor, b2 ve cf2 de dar.
5. 500 Hz'de (her 2 ms'de karar) gürültü ve gecikme puanları belirgin artıyor (usta 0,29 → 0,48 ve 0,43 → 0,71).
   Kart için anlamı: 960 MAC'lık 8 bit MLP ARM'da birkaç mikrosaniye sürer (H3 ölçümü 6,8–7,7 ns/MAC skaler,
   ~1 ns/MAC NEON), 2 ms bütçesinin çok altında; yani kontrol hızını artırmak hesap açısından serbest.
6. Sıradaki adım (train/pendubot_gurbuz.sh, ön tahmin docs/pendubot_gurbuz_tahmin.md): ustayı ve öğrencileri rastgele
   bozulmalı ortamda (train/pendubot_dr.py) eğitip aynı testi tekrarlamak.

## Gürbüz eğitim: bozulmalı ortamda usta ve öğrenciler (2026-11-27, commit 0c557df)
Script train/pendubot_gurbuz.sh (GPU makinesi, yalnızca işlemci). Ön tahmin koşudan önce kaydedildi
(docs/pendubot_gurbuz_tahmin.md). Ham özet results/pendubot_gurbuz_ozet.txt, dayanıklılık tablosu
results/pendubot_saglam_t6r_ozet.txt, tohum başına results/pendubot_saglam_t6r.csv.

Kurulum: ortam `PendubotT6R-v0` (train/pendubot_dr.py). Her bölümde altı bozulma grubunun her biri 0,4 olasılıkla
etkin, değerler yarışma aralıklarından rastgele. Usta, nominal 6 Nm ustadan 20M adım PPO ile devam etti (VecNormalize
dondurulmuş). Öğrenciler aynı ortamda DAgger ile eğitildi: 8 bit `--olcek max` 64, 32x32, 64x64 ve float 64, 5 tohum.

Not: İlk koşu 8,1M adımda bir bölümün NaN üretmesiyle durdu. Ortama koruma eklendi (15791c2): sonlu olmayan durumda ya da
|hız| > 100 rad/s olunca bölüm biter, ödül 0. Bu yüzden rastgele politikanın bozulmalı ortamdaki ödülü biraz düşük
(15,8, nominalde 18,7). Gürbüz ustanın bozulmalı ortamdaki ödülü 575,4. Nominal ustanın nominal ortamdaki ödülü 872,7.

### Test puanı (100 test tohumu, normalize)
Nominal ortam nominal ustaya, bozulmalı ortam gürbüz ustaya göre normalize. Öğrenciler 5 tohum ortalaması.

| Ağ | Eğitim | Nominal ortam | 0,90'ı geçen | Bozulmalı ortam |
|---|---|---|---|---|
| usta | nominal | 1,000 | 1/1 | 0,776 |
| usta | bozulmalı | 1,020 | 1/1 | 1,000 |
| 8 bit 64 | nominal | 0,975 | 5/5 | 0,687 |
| 8 bit 64 | bozulmalı | 0,900 | 2/5 | 0,925 |
| 8 bit 32x32 | nominal | 0,978 | 5/5 | 0,719 |
| 8 bit 32x32 | bozulmalı | 0,959 | 5/5 | 0,983 |
| 8 bit 64x64 | nominal | 0,987 | 5/5 | 0,744 |
| 8 bit 64x64 | bozulmalı | 0,992 | 5/5 | 0,975 |
| float 64 | nominal | 0,998 | 5/5 | 0,714 |
| float 64 | bozulmalı | 1,011 | 5/5 | 1,003 |

### Yarışma dayanıklılık puanı (genel; tohum ortalaması, parantezde en kötü tohum)

| Ağ | MAC | Nominal eğitim, 100 Hz | Gürbüz eğitim, 100 Hz | Nominal eğitim, 500 Hz | Gürbüz eğitim, 500 Hz |
|---|---|---|---|---|---|
| usta (PPO) | – | 0,708 | **0,759** | 0,773 | 0,451 |
| float 64 | 960 | 0,700 | 0,736 (0,720) | 0,687 | 0,224 |
| 8 bit 64x64 | 5056 | 0,661 | **0,691** (0,614) | 0,717 | 0,312 |
| 8 bit 32x32 | 1504 | 0,647 | 0,593 (0,480) | 0,583 | 0,270 |
| 8 bit 64 | 960 | 0,639 | 0,466 (0,300) | 0,706 | 0,140 |

Gürbüz ustanın 100 Hz ölçütleri (nominal usta parantezde): model 0,676 (0,695), hız gürültüsü 0,476 (0,286), tork
gürültüsü 1,000 (1,000), tork tepkisi 1,000 (1,000), gecikme 0,619 (0,429), darbe 0,780 (0,840).

### Tahminler

| Tahmin | Sonuç | Durum |
|---|---|---|
| G1 gürbüz usta genel ≥ 0,758 | 0,759 (+0,051) | TUTTU (sınırda) |
| G2 gürbüz usta hız gürültüsü > 0,29 | 0,476 | TUTTU |
| G3 gürbüz usta nominal ortamda ≥ 0,90 | 1,020 | TUTTU |
| G4 gürbüz 8 bit öğrenciler nominal eğitilenden yüksek ve gürbüz ustanın en çok 0,10 altında | yalnızca 64x64 (0,691; −0,068). 64: 0,466 < 0,639, 32x32: 0,593 < 0,647 | TUTMADI |
| G5 gürbüz 8 bit 64 nominal ortamda ≥ 4/5 tohumda 0,90'ı geçer | 2/5 | TUTMADI |

### Bulgular
1. Bozulmalı eğitim ustayı 100 Hz'de 0,708'den 0,759'a çıkardı. Kazanç hedeflenen iki zayıf ölçütte: hız gürültüsü
   0,29 → 0,48 ve gecikme 0,43 → 0,62. Nominal ortamdaki başarı düşmedi (1,02). Bu puan lider tablosunda TVLQR (0,767)
   ve History SAC (0,770) düzeyinde, AR-EAPO'nun (0,913) altında.
2. Gürbüzlüğü küçük 8 bit ağa aktarmak zor. Gürbüz eğitilen 8 bit 64, nominal eğitilenden daha kötü: 0,466'ya karşı
   0,639, en kötü tohum 0,300. Nominal ortamda da 5 tohumun yalnızca 2'si 0,90'ı geçiyor. Aynı boyuttaki float 64 ise
   0,736 alıyor (gürbüz ustanın %97'si). Yani 64 nöronda darboğaz 8 bit hassasiyet. Gürbüzlüğü koruyan en küçük 8 bit
   ağ 64x64: 0,691, gürbüz ustanın %91'i, 5/5 tohum nominalde başarılı. 5056 MAC, 8 bit 64'ün 5,3 katı.
3. Gürbüz eğitilen her politika 500 Hz'de çöküyor. Usta 0,773'ten 0,451'e, 8 bit 64 0,140'a düşüyor. Öğrencilerin
   çoğu 500 Hz'de bozulmasız x0 = 0 bölümünü bile tamamlayamıyor. Nominal eğitilenler ise 500 Hz'de iyileşiyordu. Sebep
   incelenmedi. Olası açıklama: bozulmalı ortamda tork tepkisi (r) ve gürültü her 10 ms'lik kararda uygulanıyor.
   Politika bu zaman ölçeğine göre yüksek kazançlı bir davranış öğrenmiş olabilir, 2 ms'de çağrılınca da aşırı tepki
   veriyor olabilir. Bu test edilmedi. Sonuç olarak gürbüz politika için hızlı karar (kartın sağlayabileceği 500 Hz)
   ancak 500 Hz'de eğitilirse işe yarar.
4. Hesap açısından: gürbüzlük için gereken 8 bit 64x64, ARM'da NEON ile 6,6 µs, skaler 38,0 µs (docs/pb_arm_sonuc.md).
   10 ms'lik periyodun çok altında. FPGA'da Latency stratejisiyle sığmaz: LunarLander 64x64 b8 OOC'de 74.789 LUT
   tutmuştu, çipte 17.600 LUT var.

## 500 Hz çöküşünün tanısı (2026-11-27, commit 67ec83d)

Ön tahmin: docs/pendubot_hiz_tahmin.md (b795954). Ham sonuç: results/pendubot_hiz_ozet.txt, pendubot_hiz.csv,
pendubot_hiz_davranis.csv.

| Ağ | Eğitim | 100 Hz | 125 | 167 | 250 | 500 Hz |
|---|---|---|---|---|---|---|
| usta | nominal | 0,708 | 0,717 | 0,773 | 0,739 | 0,773 |
| float 64 | nominal | 0,700 | 0,703 | 0,719 | 0,721 | 0,687 |
| 8 bit 64x64 | nominal | 0,661 | 0,678 | 0,700 | 0,707 | 0,717 |
| usta | gürbüz | 0,759 | 0,758 | 0,717 | 0,506 | 0,451 |
| float 64 | gürbüz | 0,736 | 0,700 | 0,524 | 0,353 | 0,224 |
| 8 bit 64x64 | gürbüz | 0,691 | 0,675 | 0,625 | 0,460 | 0,312 |

500 Hz'de müdahale (genel puan):

| Ağ (gürbüz) | yok | +4 ms gecikme | +8 ms gecikme | son 5 komutun ortalaması |
|---|---|---|---|---|
| usta | 0,451 | 0,694 | 0,749 | 0,375 |
| float 64 | 0,224 | 0,533 | 0,748 | 0,323 |
| 8 bit 64x64 | 0,312 | 0,630 | 0,690 | 0,419 |

| | Tahmin | Sonuç | Durum |
|---|---|---|---|
| H1 | Gürbüzlerde puan hızla düşer, 250 Hz'de 100 Hz'den ≥ 0,10 aşağıda | üçünde de tekdüze düşüş; 250 Hz farkı 0,25 / 0,38 / 0,23 | TUTTU |
| H2 | Nominallerde her hız 100 Hz'den en çok 0,10 farklı | en büyük fark 0,065 | TUTTU |
| H3 | 500 Hz'de başarısız gürbüzlerin ≥ 2/3'ü tepeye varır | 8 başarısız bölümün 8'i tepeye vardı (0,79-1,29 s), son 5 s'nin yalnızca %11-31'i tepede | TUTTU |
| H4 | 100 Hz'de gürbüzler eylemi ≥ 1,5 kat sık değiştirir | tersi: gürbüz usta 40,3/s, nominal 75,1/s | TUTMADI |
| H5 | 5 komut ortalaması ustayı ≥ 0,605'e getirir, 8 ms gecikme getirmez | tersi: ortalama 0,375, 8 ms gecikme 0,749 | TUTMADI |

### Bulgular

1. Sebep büyük olasılıkla gecikme varsayımı. Bozulmalı ortam ölçüme 0-40 ms rastgele gecikme ekliyor
   (train/pendubot_dr.py). En olası açıklama: gürbüz politikalar bu gecikmeyi telafi edecek şekilde eylemi öne alıyor;
   500 Hz'de gecikme yokken bu telafi fazla geliyor, politika salınıma giriyor ve tepede duramıyor. Bu mekanizma bir
   hipotez: ölçülen, +8 ms'nin puanı geri getirmesi. Eylem tutma süresi, geri besleme fazı ve ölçüm sıklığı da hızla
   birlikte değişiyor; gecikmeyle tutma süresini ayrı ayrı değiştiren deney yapılmadı. Ayrıca bu deneyde gecikme
   geçmiş gerçek duruma o anki gürültü eklenerek uygulanıyor, gerçek bir sensör tamponu değil. Ölçüme 8 ms gecikme geri eklenince usta 0,451'den 0,749'a
   dönüyor, 100 Hz'deki 0,759'a çok yakın. Yumuşatma (komut ortalaması) işe yaramıyor.
2. Davranış: 500 Hz'de gürbüz politikalar tepeye nominaller kadar hızlı varıyor (0,8-0,9 s), sonra düşüyor. 100 Hz'de
   ise gürbüzler nominallerden daha az ve daha küçük adımlarla eylem değiştiriyor (40/s, ortalama fark 0,49; nominal
   75/s, 1,76). 500 Hz'de bu sayı 216-226/s'ye, uç eylem oranı %1'den %5-15'e çıkıyor.
3. 100 Hz'deki 10 ms'lik tutma da bir gecikme gibi davranıyor: 500 Hz'de bu ortadan kalkınca politikanın gördüğü
   toplam gecikme küçülüyor. Bu yüzden "hızlı karar gürbüz politikaya zarar veriyor" denemez. Doğru ifade: gürbüz
   politika, eğitimdeki gecikme dağılımına bağlı. Hızlı karar ancak eğitim de aynı hızda ve gerçek sistemin gecikme
   dağılımıyla yapılırsa işe yarar.

## Gürbüzlük için en küçük 8 bit ağ (2026-11-27, commit a564a50)

Ön tahmin: docs/pendubot_boyut_tahmin.md (b795954). Ham sonuç: results/pendubot_boyut_ozet.txt. Hepsi gürbüz
(bozulmalı) eğitim, 5 tohum ortalaması, 100 Hz.

| Ağ | MAC | Nominal ortam (0,90 geçen) | Bozulmalı ortam | Genel, 100 Hz | Genel, 500 Hz |
|---|---|---|---|---|---|
| 8 bit 64 | 960 | 0,900 (2/5) | 0,925 | 0,466 | 0,140 |
| 8 bit 96 | 1440 | 0,953 (5/5) | 0,936 | 0,556 | 0,136 |
| 8 bit 32x32 | 1504 | 0,959 (5/5) | 0,983 | 0,593 | 0,270 |
| 8 bit 128 | 1920 | 0,975 (5/5) | 0,955 | 0,643 | 0,178 |
| 8 bit 64x32 | 2720 | 0,981 (5/5) | 0,956 | **0,677** | 0,319 |
| 8 bit 48x48 | 3024 | 0,972 (5/5) | 0,984 | 0,627 | 0,292 |
| 8 bit 64x64 | 5056 | 0,992 (5/5) | 0,975 | 0,691 | 0,312 |
| float 64 | 960 | 1,011 (5/5) | 1,003 | 0,736 | 0,224 |
| gürbüz usta | | 1,020 | 1,000 | 0,759 | 0,451 |

Karşılaştırma için nominal eğitilen 8 bit 64: genel 0,639. Eşik (gürbüz ustanın en çok 0,10 altı): 0,659.

| | Tahmin | Sonuç | Durum |
|---|---|---|---|
| S1 | Tek katmanda 64 < 96 < 128 | 0,466 < 0,556 < 0,643 | TUTTU |
| S2 | Yeni ağlardan biri ≥ 0,659 ve nominalde 5/5 | 64x32: 0,677, nominalde 5/5 | TUTTU |
| S3 | 8 bit 128: 0,60-0,70 | 0,643 | TUTTU |
| S4 | 48x48 > 128 | 0,627 < 0,643 | TUTMADI |

### Bulgular

1. Gürbüzlüğü koruyan en küçük 8 bit ağ **64x32 (2720 MAC)**. Not: tablodaki "nominal ortam 5/5", rastgele
   başlangıçlı nominal ortamda normalize ödülün 0,90'ı geçtiği tohum sayısı (S2'nin tanımı). Yarışmanın bozulmasız,
   tam x0 = 0 tek bölümünde 64x32 100 Hz'de **4/5** başarılı (results/pendubot_500_ilk/pendubot_500_ozet.txt); en kötü
   tohumun genel puanı 0,649. Genel 0,677, gürbüz ustanın %89'u, nominal eğitilen
   8 bit 64'ten (0,639) yüksek. 64x64'ün (5056 MAC) yarısından küçük. Tek katmanlı 128 (1920 MAC) 0,643 ile eşiğin
   hemen altında.
2. Aynı MAC'ta derinlik her zaman kazandırmıyor: 48x48 (3024 MAC) 128'den (1920) düşük. 64x32'nin üstünlüğü ilk
   katmanın genişliğinden geliyor olabilir (64 ile 48). Bu test edilmedi.
3. Bütün gürbüz ağlar 500 Hz'de çöküyor (0,14-0,32). Sebebi yukarıdaki tanı: eğitimdeki gecikme dağılımı.
4. Donanım açısından: ARM NEON'da 64x32 için yaklaşık 3,5-4,5 µs bekleniyor (ölçülmedi; 32x32 2,50 µs ile 64x64
   6,62 µs arasından). FPGA'da bu ağ için çekirdek üretecinin iki gizli katmanı desteklemesi gerekiyor
   (docs/pb_fpga_plan.md, adım 5).

## Gürbüz eğitim 500 Hz'de (C seçeneği, 2026-11-27, commit 2cce45d)

Ön tahmin: docs/pendubot_500_tahmin.md (b58b90e). Ham sonuç: results/pendubot_500_ozet.txt, pendubot_500.log.

**Usta eğitimde çöktü.** 100 Hz gürbüz ustadan devam edildi. İlk günlük satırında (100k adım, ilk 16 bölüm, en fazla 4
PPO güncellemesi) 500 Hz bozulmalı ortamda ortalama bölüm ödülü 720'ydi (ödül × 1/5, 100 Hz ile aynı ölçek). 2M adımda
380'e, 2,1M'de 361'e düştü ve 40M adım boyunca toparlanmadı (297-438 arası, son 369). Test: R 317,4 (100 Hz gürbüz usta kendi ortamında 575,4).

Yarışma dayanıklılık testi (genel puan):

| Ağ | 100 Hz eğitim, 100 Hz test | 100 Hz eğitim, 500 Hz test | 500 Hz eğitim, 500 Hz test | 500 Hz eğitim, 100 Hz test |
|---|---|---|---|---|
| usta | 0,759 | 0,451 | 0,000 | 0,012 |
| 8 bit 64 | 0,466 | 0,140 | 0,002 | 0,002 |
| 8 bit 64x32 | 0,677 | 0,319 | 0,000 | 0,000 |
| 8 bit 64x64 | 0,691 | 0,312 | 0,002 | 0,001 |
| float 64 | 0,736 | 0,224 | 0,003 | 0,002 |

500 Hz'de eğitilen hiçbir politika bozulmasız x0 = 0 bölümünü bile başaramadı (iki test hızında da 0/21: usta ve
dört türden beşer öğrenci). Öğrencilerin kendi
ortamlarındaki puanı 0,92-0,99, ama bu çökmüş ustaya göre normalize. Yani öğrenciler bozuk ustayı iyi taklit etti:
göreli taklit puanı görevin çözüldüğünü göstermiyor (64x32: normalize 0,989 ve 5/5, yarışma puanı 0,000 ve 0/5).

| | Tahmin | Sonuç | Durum |
|---|---|---|---|
| C1 | 500 Hz usta, 500 Hz testinde 0,76-0,88 | 0,000 | TUTMADI |
| C2 | 500 Hz usta 100 Hz testinde ≥ 0,10 daha düşük | 0,012 ile 0,000, ikisi de sıfıra yakın | TUTMADI |
| C3 | Her öğrenci türü 500 Hz testinde ≥ 0,20 yüksek | hepsi 0,000-0,003 | TUTMADI |
| C4 | 64x32 eşiği geçer, nominalde 5/5 | 0,000, 0/5 | TUTMADI |
| C5 | 8 bit 64 eşiğin altında | 0,002 (bütün ağlar çöktüğü için anlamsız) | TUTTU (değersiz) |
| C6 | Usta gecikme ölçütü > 0,619 | 0,000 | TUTMADI |

### Bulgular
1. Bu sonuç 500 Hz'de hızlı kararın değil, eğitim yönteminin başarısızlığı. Ön tahmin bu durumu önceden
   ayırmıştı: "Usta yakınsamazsa bu yöntemin değil eğitim bütçesinin sınırı olarak raporlanır."
2. Olası sebep (test edilmedi): sıcak başlangıçta gamma 0,995'ten 0,999'a, n_steps 256'dan 1280'e, ödül ölçeği
   1/5'e değişti. Değer ağı eski ufka göre eğitilmişti. İlk güncellemelerde avantaj tahminleri yanlış olunca politika
   bozuldu ve donuk ödül normalizasyonu altında geri dönemedi. Çöküş ilk 2M adımda (yaklaşık ilk 100 güncellemede,
   2M / 20.480) oldu. Sonradan bulunan ikinci olası neden: batch 256'da kaldığı için güncelleme başına 800 gradyan adımı
   atıldı (100 Hz eğitimde 160). Hangisinin etkili olduğu ayrıştırılmadı; 2. deneme ikisini birlikte düzeltiyor.
3. Başlangıç noktası ilginç: 100 Hz gürbüz usta, neredeyse eğitilmeden (ilk 4 güncelleme içinde) 500 Hz bozulmalı
   ortamda 720 aldı. Yarışma
   testindeki 0,451 ile çelişir gibi görünüyor. Sebep büyük olasılıkla şu: eğitim ortamında bozulmaların her biri
   %40 olasılıkla etkin, testte ise her bölümde tek bir bozulma ızgaranın uç değerine kadar gidiyor.

## Eski gürbüz öğrenciler 500 Hz'de +8 ms ile ve dayanıklılık puanının sayısal gürültüsü (2026-11-27)

Keşif koşusu (keşif kuralı: ön tahmin dosyası yok, beklenti commit iletisinde). Komutlar:
`python train/pendubot_hiz.py --ek_kontrol` (e8c9f3c, beklenti: 64x32 +8 ms ≥ 0,60) ve
`python train/pendubot_gurultu.py`. Ham sonuç: results/pendubot_hiz_ek_ozet.txt, pendubot_hiz_ek.csv,
pendubot_gurultu_ozet.txt, pendubot_gurultu.csv, pendubot_gurultu_bolum.npz. Hepsi bulutta koştu.

### +8 ms (100 Hz'de gürbüz eğitilen 8 bit öğrenciler, 5 tohum ortalaması, parantezde en kötü tohum, tek ölçüm)

| Ağ | 100 Hz | 500 Hz | 500 Hz +4 ms | 500 Hz +8 ms |
|---|---|---|---|---|
| 8 bit 64 | 0,484 (0,201) | 0,147 (0,080) | 0,213 (0,107) | 0,496 (0,233) |
| 8 bit 128 | 0,614 (0,571) | 0,170 (0,112) | 0,471 (0,176) | 0,665 (0,601) |
| 8 bit 64x32 | 0,663 (0,579) | 0,323 (0,176) | 0,588 (0,477) | 0,716 (0,663) |

Beklenti tuttu: üç ağda da +8 ms puanı 100 Hz düzeyine geri getiriyor, hatta biraz geçiyor. Ustada görülen
(0,451 → 0,749) öğrencilerde de var.

### Puan kayan nokta düzeyinde kaotik

Yukarıdaki 100 Hz sütunu, aynı ağların daha önce GPU makinesinde ölçülen puanlarından farklı çıktı (30 satırın 30'u;
örneğin 64x32 s0: GPU makinesi 0,688, bulut 0,656, 722 bölümün 182'sinin sonucu farklı). Kod ve ağırlıklar aynı. Neden:
robustness_v2 yalnızca 10. saniyedeki son durumu sayıyor ve 9 düzeyli politikalar tepede tam durmuyor, küçük
salınımla dolaşıyor. Bu durumda yörünge, sayısal farkları üstel büyütüyor. Deneme: m1'i 1e-12 oranında değiştirmek
(j = 1..7, m1 × (1 + j·1e-12)) bölümlerin %15-40'ının sonucunu çeviriyor. İki makinedeki numpy ve işlemci farkı da
aynı etkiyi yapıyor.

8 ölçümün ortalaması (j = 0..7), 5 tohum ortalaması ± ölçümler arası std:

| Ağ | 100 Hz | 500 Hz +8 ms | Tek ağın std'si (tohum başına) | Sonucu belirsiz bölüm |
|---|---|---|---|---|
| 8 bit 64 | 0,472 ± 0,019 | 0,469 ± 0,017 | 0,021-0,049 | %79-80 |
| 8 bit 128 | 0,617 ± 0,012 | 0,659 ± 0,016 | 0,020-0,039 | %70-75 |
| 8 bit 64x32 | 0,678 ± 0,011 | 0,710 ± 0,009 | 0,015-0,031 | %55-65 |

"Sonucu belirsiz": 8 ölçümün bazısında başarılı, bazısında başarısız. Usta bu ölçümde yok (dosyası bulutta değil).

Öteki gürbüz öğrenciler (aynı ölçüm, results/pendubot_gurultu_ek_ozet.txt):

| Ağ | MAC | 100 Hz | 500 Hz +8 ms |
|---|---|---|---|
| 8 bit 96 | 1440 | 0,552 ± 0,013 | 0,526 ± 0,018 |
| 8 bit 32x32 | 1504 | 0,613 ± 0,013 | 0,656 ± 0,011 |
| 8 bit 48x48 | 3024 | 0,628 ± 0,017 | 0,664 ± 0,012 |
| 8 bit 64x64 | 5056 | 0,684 ± 0,008 | 0,720 ± 0,013 |
| float 64 | 960 | 0,756 ± 0,009 | 0,754 ± 0,007 |

8 ölçüm ortalamasıyla 100 Hz sıralaması: 64 (0,472) < 96 (0,552) < 32x32 (0,613) ≈ 128 (0,617) < 48x48 (0,628) <
64x32 (0,678) ≈ 64x64 (0,684) < float 64 (0,756). Eşiği (0,659) geçen 8 bit ağlar yalnızca 64x32 ve 64x64.

### Bulgular

1. Tek bir ağın tek bir puanı yaklaşık ± 0,03 sayısal gürültü taşıyor (std ortancası 0,028); 8 ölçümde en küçük ile en büyük arası 0,16'ya
   kadar çıkıyor. 5 tohum ortalamasında gürültü ± 0,01-0,02. Tek ölçümler arasında 0,05'ten küçük farklar
   yorumlanmamalı.
2. Bundan sonra dayanıklılık puanı, 8 ölçümün ortalaması olarak verilir (`train/pendubot_gurultu.py`). Karşılaştırılan
   politikalar aynı makinede ölçülür.
3. Eski sonuçların yeniden okunuşu: 128'in 100 Hz puanı 0,617 ± 0,012 (GPU makinesindeki tek ölçüm 0,643), eşik 0,659'un
   açıkça altında. 64x32 0,678 ± 0,011 ile eşiği geçiyor, ama pay küçük (8 ölçümün en küçüğü 0,663).
4. Kritik karar teşhisi için sonuç: 128'in başarısız bölümlerinin çoğu belirsiz. Kesin başarısız olanlar yalnızca
   %13 civarında ve neredeyse hepsi tepeye varıp sonra tutunamayan bölümler. Teşhis bu yüzden yalnızca kesin
   başarısız bölümlerde, plasebo kontrollü yapılacak (`train/pendubot_kritik.py`, usta dosyası gerekiyor).
5. 500 Hz 2. denemenin D3 ve D5 tahminleri tek ölçümlü eşiklerle (0,451 ve 0,319) karşılaştırma yapıyor. Notlanırken
   iki taraf da aynı makinede 8 ölçümle ölçülecek.
6. Bu durum yalnızca bizim ayrık eylemli (9 düzey) politikalarımız için ölçüldü. Yarışmadaki sürekli
   denetleyicilerin (LQR vb.) puanı daha az kaotik olabilir; bu ölçülmedi.

## Kritik karar teşhisi ve ustanın gürültü ölçümü (2026-11-30, bulut)

Usta dosyası GPU makinesinden buluta geldi (c058488), ikisi de bu yüzden bugün koştu.

### Ustanın 8 ölçümlü puanı (`results/pendubot_gurultu_usta_ozet.txt`)

| | j = 0 | 8 ölçüm ortalaması | std | Sonucu değişen bölüm |
|---|---|---|---|---|
| Gürbüz usta, 100 Hz | 0,742 | 0,752 | 0,015 | %10 |
| Aynı usta, 500 Hz + 8 ms | 0,782 | 0,771 | 0,012 | %7 |

- Ustanın puanı öğrencilerden daha az kaotik: 1e-12'lik dokunuş bölümlerin %7-10'unu çeviriyor, 8 bit öğrencilerde
  %15-40.
- Eşik kuralı "ustanın 0,10 altı" 8 ölçümle 0,652 veriyor (eski tek ölçümle 0,659, GPU makinesi). Sonuç değişmiyor: 64x32
  (0,678) ve 64x64 (0,684) geçiyor, 48x48 (0,628) ve 128 (0,617) geçmiyor.
- 500 Hz 2. denemenin asıl çıtası (100 Hz usta + 8 ms gecikme) 8 ölçümle 0,771. D kriterleri bununla, aynı makinede
  notlanacak.

### Kritik karar teşhisi (`train/pendubot_kritik.py`, `results/pendubot_kritik_ozet.txt`)

Öğrenci gürbüz 8 bit 128, 5 tohum, 100 Hz. Yalnızca 8 ölçümün hepsinde başarısız bölümler (479 bölüm), bölüm başına en
çok 10 karar noktası, toplam 4.790 nokta. Her noktada iki dal: U = o tek kararda ustanın eylemi, Y = aynı büyüklükte
ters yönde değişiklik (plasebo). Boş dal denetimi GEÇTİ (ana koşunun son durumu bit bit).

Beklenti (721097a): U, Y'nin en az 2 katı kurtarırsa kritiklik ağırlıklı DAgger denenir. **Tutmadı.**

| | U kurtardı | Y kurtardı |
|---|---|---|
| Bütün noktalar | %4,7 (225/4.790) | %5,4 (260/4.790) |
| Tepede (4.105 nokta) | %4,4 | %5,2 |
| Salınımda (685 nokta) | %6,4 | %6,7 |
| Ustanın log-olasılık farkı yüksek üçte bir | %4,9 | %5,6 |
| Bölüm düzeyi: en az bir dal kurtardı | %28,2 | %30,1 |

- Ustanın eylemi rastgele ters yönlü bir sarsıntıdan daha çok kurtarmıyor (yalnız U 176, yalnız Y 211, işaret testi
  p = 0,08, fark Y lehine). Ustanın ne kadar emin olduğu da (log-olasılık farkı) bir şey değiştirmiyor.
- Kesin başarısız bölümlerin neredeyse hepsi tepeye varıp sonra düşüyor (479'un 467'si). Tek bir kararı değiştirmek
  ~%5 kurtarıyor, ama bu yönden bağımsız: kaotik sistemde herhangi bir küçük sarsıntı sonucu çevirebiliyor.
- Okuma: 128'in başarısızlığı birkaç kritik karardan değil, tepede sürekli gevşek dengelemeden geliyor. Kritiklik
  ağırlıklı DAgger bu yüzden denenmiyor. Dayanıklılık için yol daha büyük ağ (64x32, 64x64) ya da daha ince eylem
  (9 düzeyden fazlası, ölçülmedi).

## Gürbüz eğitim 500 Hz'de, 2. deneme (C seçeneği, 2026-11-30, GPU makinesi d5fb793 + bulut 8 ölçüm)

Ön tahmin: `docs/pendubot_500b_tahmin.md` (koşudan önce, 729fe8b). GPU makinesi özeti `results/pendubot_500_ozet.txt`,
varyant seçimi `results/pendubot_500_secim.txt`. 8 ölçümlü puanlar bulutta (`train/pendubot_gurultu.py`,
`results/pendubot_gurultu_500b_*_ozet.txt`); usta dosyaları 174b5db ile buluta geldi.

Koşu çökmeden bitti. İki öğrenme hızı da durma kuralını geçti; doğrulamayla lr 1e-4 seçildi (en iyi 837,3, adım 12,5M).
Doğrulama 20 bölümde 640-837 arasında zıplıyor, bu yüzden 17 ölçümün en iyisini seçmenin içinde şans payı var.

### 8 ölçümlü puanlar (bulut; öğrenciler 5 tohum ortalaması)

| | 500 Hz | 500 Hz + 8 ms | 100 Hz |
|---|---|---|---|
| Usta, 100 Hz'de eğitilen | 0,439 ± 0,039 | 0,771 ± 0,012 | 0,752 ± 0,015 |
| Usta, 500 Hz'de eğitilen | 0,500 ± 0,020 | 0,792 ± 0,006 | 0,775 ± 0,009 |
| 8 bit 64x32, 100 Hz'de eğitilen | 0,320 ± 0,008 | 0,710 ± 0,009 | 0,678 ± 0,011 |
| 8 bit 64x32, 500 Hz'de eğitilen | 0,548 ± 0,016 | 0,653 ± 0,008 | 0,644 ± 0,016 |

± = 8 ölçüm arasındaki std (öğrencilerde tohum ortalamasının std'si). 500 Hz'de eğitilen 64x32'nin tohumları çok
dağınık: 500 Hz'de 0,394-0,653, +8 ms ile 0,383-0,803 (100 Hz'de eğitilenlerde +8 ms ile 0,697-0,719 aralığındaydı).

### Tahminler

| | Tahmin | Sonuç |
|---|---|---|
| D1 | Isınma sonunda (2M) ödül ≥ 650 | **Tutmadı**, kıl payı: 641,1 (iki varyant aynı; politika donuk, ısınmada 614-717 arası) |
| D2 | Durma kuralı tetiklenmez | **Tuttu**: 5M'de 650,1 (1e-4) ve 640,2 (3e-4) |
| D3 | 500 Hz'de eğitilen usta 500 Hz'de 100 Hz ustayı geçer | **Tuttu**: 8 ölçümle 0,500 > 0,439 (GPU makinesi tek ölçüm 0,506 > 0,451) |
| D4 | Seçilen usta 500 Hz'de bozulmasız x0 = 0 bölümünü başarır | **Tutmadı** (GPU makinesi, tek bölüm) |
| D5 | 500 Hz'de 64x32, 100 Hz karşılığından yüksek | **Tuttu**: 8 ölçümle 0,548 > 0,320 |
| D6 | En iyi doğrulama adımı 0 değil | **Tuttu**: 12,5M (şans payıyla, yukarıda) |

### Bulgular

- **Asıl çıtayı geçmedi.** 500 Hz'de eğitmek, 100 Hz ustaya 8 ms gecikme eklemenin yerini tutmuyor: usta 0,500'e
  karşı 0,771, 8 bit 64x32 0,548'e karşı 0,710. 500 Hz'de çalıştırmak gerekiyorsa en iyi yol hâlâ 100 Hz'de eğitip
  ölçüme 8 ms gecikme eklemek.
- 500 Hz'de eğitilen usta da gecikme olmadan 500 Hz'de çöküyor (0,500), +8 ms ile toparlanıyor (0,792). Yani 500 Hz
  çöküşünün çaresi eğitim değil, gecikme. 500 Hz eğitimi ustayı biraz iyileştirdi (+8 ms ile 0,771 → 0,792, 100 Hz'de
  0,752 → 0,775), ama bu tek eğitim tohumu ve doğrulamadaki şans payıyla seçilmiş bir ağırlık; genellenemez.
- Ustadaki küçük kazanç öğrencilere geçmedi: 500 Hz'de eğitilen 64x32 +8 ms ile 0,653 (eskisi 0,710), 100 Hz'de
  0,644 (eskisi 0,678, eşik 0,652'nin altında). Tohumlar arası fark çok büyük; damıtma 500 Hz ortamında daha kararsız.
- Rapor için C seçeneği negatif sonuç: "500 Hz'de yeniden eğitmek gerekmiyor; 8 ms gecikme ucuz ve daha iyi."
