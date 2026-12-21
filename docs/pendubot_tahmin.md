# Pendubot deneme kosusu: on tahmin (kosudan ONCE yazildi, 2026-11-24)

Bu dosya kosudan sonra degistirilmez. Sonuc docs/pendubot_sonuc.md'ye yazilir ve buna gore degerlendirilir.

## Kurulum
- **Gorev:** train/pendubot.py, `Pendubot-v0`. Cift sarkac, yalnizca omuz motoru tahrikli, asagi sarkik durumdan
  baslayip tepeye cikmak ve orada kalmak.
  - Model: RealAIGym double_pendulum paketindeki denklemlerin aynisi (M, C, G, F; surtunme b q' + cf atan(100 q')).
  - Parametreler: paketin tanimlanmis parametre dosyasindan, train/pendubot_param.py ile okunur. Tork siniri o
    dosyanin tl1 degeri.
  - Benzetim: RK4, dt 0,01 s, bolum 1000 adim (10 s).
  - Eylem: 9 tork kademesi. Gozlem 6 boyutlu: cos/sin q1, cos/sin q2, q1', q2'.
  - Odul: u1 * u2 / (1 + 0,05 (q1'^2 + q2'^2)). u1 ve u2 iki baglantinin dikligi; hiz carpani tepeden donerek gecmeyi
    cezalandirir (yalniz u1 * u2 ile bulut ustasi tepede durmak yerine donuyordu).
- **Basari** (raporlanan ek olcut): son 2 s boyunca uc nokta yuksekligi en az 0,9 (l1 + l2).
- **Usta:** PPO, 5M adim, gozlem normalizasyonlu. Usta basarisi 0,80'in altindaysa kosu durur ve bu dosyadaki
  tahminler degerlendirilmez (kurulum duzeltilir, yeni on tahmin yazilir).
- **Ogrenciler:** DAgger, onceki gorevlerle ayni.
  - Klasik ogrenciler, 5 tohum: dogrusal (8 bit, 4 bit, float); 16, 32, 64, 32x32, 64x64 noron 8 bit;
    16, 64, 32x32 noron float.
  - Kapi aglari: esit aralikli K=64 termometre (W=12); 2x1024, 3x1024, 4x1024, tau 16; 3 tohum.

## Bilinen on bilgi (bulut on denemesi, GECICI parametreler, raporlanmaz)
Gercek parametreler henuz okunmadi. Bulutta gecici degerlerle (m 0,6/0,6 kg, l 0,2/0,3 m, nokta kutle, surtunmesiz)
yapilan on deneme, tohum 0:
- Usta: tork siniri 2 Nm'de R 715, 4 Nm'de R 920 (30/30 bolumde son 2 s tepede).
- 4 Nm ile ogrenciler (test norm): dogrusal float 0,29; 16 float 0,88; 64 float 1,00; 32x32 float 1,00; 64x64 float 1,00;
  128 float 1,01; 16 b8 0,38; 64 b8 0,60; 32x32 b8 0,80.
- Yani bu gorevde 8 bit nicemleme belirgin zarar veriyor. Asagidaki tahminler bu bilgiyle yazildi.
- **Gecme kurali:** test norm >= 0,90 (test tohumlari 20000-20099).

## Tahminler
1. **Dogrusal politika hic gecmez.** 3 bit seciminin 15 kosusunun hicbiri 0,90'a ulasmaz, ortalama norm 0,5'in
   altinda kalir.
   - Gerekce: dogrusal geri besleme yalnizca tepede dengeler. Asagidan kaldirmak icin enerji pompalama gibi dogrusal
     olmayan bir kural gerekir (RealAIGym yarismalarinda hicbir dogrusal denetleyici salinimi tek basina yapmadi).
2. **Float MLP yeter.** 64 ve 32x32 float MLP 5/5 gecer.
3. **8 bit MLP'ler zorlanir.** 16, 32 ve 64 noron 8 bit 5/5 gecmez; 5/5 gecen 8 bit ag olursa yalnizca 32x32 ya da
   64x64'tur.
   - Gerekce: bulut on denemesi. CartPole saliniminda 16 noron 8 bit yetmisti, Pendubot daha hassas.
4. **Kapi aglari gecemez.** K=64u'da 2x1024, 3x1024 ve 4x1024'un hicbiri uc tohumun hepsinde 0,90'a ulasmaz.
   - Gerekce: 8 bit girisli MLP bile zorlaniyor; K=64 termometre yaklasik 6 bitlik giris. Swing-up'ta derin aglar
     gecti, bu yuzden bu tahmin en belirsiz olani.

## Karar kurali
- Tahmin 1 ve 2 tutarsa Pendubot zor gorev olarak kabul edilir (8 bit ve kapi aglari sonucu ne olursa olsun
  raporlanir).
- Dogrusal politika gecerse (tahmin 1 tutmazsa) Pendubot reddedilir. Yerine arabada cift sarkac denenir.
- Float MLP de gecemezse (tahmin 2 tutmazsa) gorev bu kurulum icin fazla zordur. Once usta ve egitim butcesi
  incelenir.
