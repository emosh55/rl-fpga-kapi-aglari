# Termometre çözünürlüğü (K) taraması ve H1 güven aralıkları (2026-11-23)

GPU makinesi kuyruğunun 3. ve 4. adımları (train/kuyruk.sh, train/k_tarama.sh). Commit'ler: dae1c4d ve 7d892c0.
- Ham özet results/k_tarama_ozet.txt, seçilen tau results/tau_secimi_k_tarama.txt.
- Güven aralıkları docs/h1_guven.md (analysis/h1_guven.py, %95 bootstrap, 20000 tekrar).
- Kural öncekiyle aynı:
  - tau yalnızca seçim kümesiyle seçildi (tohum 0-2 ortalaması);
  - seçilen tau 5 tohumda eğitildi;
  - geçme = 5 tohumun hepsi test norm ≥ 0.90.
- Eşikler aynı uzman durumlarından alındı (train/esik_k.py). Bu betik K=16'yı birebir üretmeden çalışmıyor.

## Yeten en küçük ağ, K'ya göre
| Görev | K | W (kelime) | Yeten en küçük ağ | Kullanılan kapı | Test norm (5 tohum) | %95 aralık (tohum) |
|---|---|---|---|---|---|---|
| CartPole | 4 | 1 | 2x16 t1 | 32 | 0.978 | 0.948-0.997 |
| CartPole | 8 | 1 | yok (2x32 t3: 4/5) | - | 0.918 | 0.830-0.977 |
| CartPole | 16 | 2 | 2x32 t3 | 63 | 0.999 | 0.999-1.000 |
| Acrobot | 4 | 1 | 2x24 t3 | 47 | 0.965 | 0.963-0.968 |
| Acrobot | 8 | 2 | 2x24 t1 | 47 | 0.973 | 0.972-0.975 |
| Acrobot | 16 | 3 | 2x48 t3 | 92 | 0.973 | 0.972-0.973 |
| LunarLander | 4 | 1 | yok (2x256'ya kadar en iyisi 0.774) | - | - | - |
| LunarLander | 8 | 2 | yok (2x256 t8: 0.876, 2/5) | - | - | - |
| LunarLander | 16 | 4 | 2x256 t8 | 504 | 0.934 | 0.923-0.945 |
| LunarLander | 32 | 8 | 2x256 t8 | 501 | 0.958 | -* |

*K=32 satırının aralığı h1_guven.md'de yok (o tablo K=32'yi henüz içermiyor); test ortalaması 0.958, en kötü tohum 0.936.

## Bulgular
1. **CartPole ve Acrobot için K=16 gereksiz büyükmüş.**
   - K=4 ile yeten en küçük ağ yarıya iniyor: CartPole 63 kapıdan 32'ye, Acrobot 92'den 47'ye.
   - Giriş tek kelimeye (W=1) sığıyor.
2. **LunarLander çözünürlük istiyor.**
   - K=4 ve K=8'de denenen hiçbir ağ (2x256'ya kadar) geçmiyor.
   - K=32 aynı boyutta (2x256) biraz daha iyi (0.958 ve 0.934) ama daha küçük bir ağı geçirmiyor.
   - Girişi ise iki katına çıkarıyor (W=8). Bu görev için K=16 en iyi denge noktası.
3. **CartPole'da K=8, K=4'ten kötü** (2x32: 0.918 ve 0.991; 2x16: 0.802 ve 0.978). Çözünürlük arttıkça kötüleşme
   beklenmiyordu. Sebebi incelenmedi; eşiklerin yüzdelik yerleşimi ya da tau ızgarasının darlığı olabilir.
4. **Izgara kenarı uyarısı.** Seçilen tau üç satırda ızgaranın kenarında:
   - CartPole K=4 2x16 t1 ve Acrobot K=8 2x24 t1 alt kenarda. İkisi zaten geçiyor.
   - LunarLander K=4 2x256 t16 üst kenarda. Daha büyük tau denenmedi, ama 0.774 ile 0.90 arasında büyük fark var.

## H1 güven aralıkları (docs/h1_guven.md)
- Seçilmiş ayarlarla yapılan "geçti" iddialarının hepsinin %95 alt sınırı 0.90'ın üstünde. Örnekler:
  - CartPole 2x32 K16 t3: 0.999-1.000;
  - Acrobot 2x48 K16 t3: 0.972-0.973;
  - LunarLander 2x256 K16 t8: 0.923-0.945;
  - LunarLander 2x1024 t16: 0.957-0.989.
- LunarLander sınırı kırılgan. 2x192 t8'de (378 kapı) aralık 0.907-0.954, ama bir tohum 0.895 ile geçemiyor (4/5).
  - 4 kat adımla eğitilen 2x192 çeşidi (st20000) teste göre 5/5 geçiyor (en kötü 0.913).
  - Ama seçim kümesi lr0.005 çeşidini seçti (4/5). Test sonucuna bakıp çeşit değiştirmek sızıntı olur, bu yüzden kural
    gereği yeten en küçük ağ 2x256 (504 kapı) kalıyor.
  - Bu, aynı gün yazılan "LunarLander sınırı 380-504 kapı arasında" notunu doğruluyor.
- 3x128 t6 (370 kapı): aralık 0.866-0.934, 0.90'ı içine alıyor. Geçti denemez.

## H4 için anlamı (tahmin, ölçülmedi)
- W=1, FPGA gidiş-dönüşünü en kısa hâline indiriyor: tek yazma + geçerli okuma. Loopback ölçümünden (D6, kelime başına
  yaklaşık 212 ns) yaklaşık 420 ns.
- Ama ARM tarafı da küçülüyor:
  - 32 kapılık ağ ARM'da yaklaşık 100 ns (2.7-3.2 ns/kapı);
  - K=4 termometresi 4 eşikle K=16'dakinden kısa.
- Tahmini kararlar:
  - CartPole K=4 2x16: ARM yaklaşık 200 ns, FPGA yaklaşık 500 ns (ikisi de termometre dahil). ARM yine yaklaşık 2.5 kat önde.
  - Acrobot'ta durum benzer.
- K=4 ile yeni bir kesişim noktası çıkıyor. W=1'de ARM'ın FPGA'ya yetişemediği nokta yaklaşık 130-150 kapı (hesap). Bu iki
  görevin yeten en küçük ağları bunun çok altında.
- Sonuç değişmiyor: düşük boyutlu kontrol görevlerinde yeten en küçük kapı ağı ARM'da daha hızlı. K'yı küçültmek bu
  farkı açıyor, kapatmıyor. LunarLander'da K küçültülemiyor; orada FPGA önde (1.31x, M3/NEON).
