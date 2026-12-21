# Pendubot kartta, yalnızca ARM: ön tahmin

Yazıldığı an: 2026-11-27, kart koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuç `docs/pb_arm_sonuc.md`.

## Ne ölçülüyor

Program `sw/pb_arm.c` (platform arty_ps, bitstream yok, -O2), veri ve ağ kodu `gen/gen_pb_kart.py`.
- Sekiz Pendubot (6 Nm) ağı, tohum 0: doğrusal b8, 16 / 32 / 64 / 32x32 / 64x64 b8 (`--olcek max`), 64 ve 32x32 float.
- Karar süresi (gözlem → eylem), skaler C ve NEON.
- Fizik ARM'da: RK4, dt 0,01 s, 1000 adım, `train/pendubot.py` ile aynı işlem sırası.
- Kapalı döngü: 100 test tohumu (20000-20099), dört politika (64 b8, 64 float, 32x32 b8, doğrusal b8), ayrıca 64 b8 NEON ile.

Bilgisayarda denetim (`gen/check_pb_arm.py`, GEÇTİ):
- x86'da (Python'la aynı glibc) fizik 500/500 adım ve kapalı döngü 4 politikada 100/100 bölüm birebir.
- qemu-arm'da (ARM glibc) 8 ağın altın vektörleri skaler ve NEON birebir.
- qemu-arm'da kapalı döngü birebir değil: 64 b8'de 85/100 bölüm aynı, ilk ayrılma 413. adımda. Başarı 100 bölümün
  99-100'ünde aynı. Sebep, sin/cos'un son bitteki seyrek farkı ve salınımın kaotik olması.

## Tahminler

Önceki ölçümlere dayanıyor:
- `docs/h3_arm_sonuc.md`: tamsayı MLP MAC başına 6,8-7,7 ns, girişin nicemlenmesi boyut başına 30-52 ns.
- `docs/neon_sonuc.md`: NEON MLP MAC başına 0,96-1,38 ns, artı 500-980 ns sabit yük.
- `docs/dongu_sonuc.md`: CartPole fiziği ARM'da 366 ns (bir sin, bir cos).

Tahminler:
- **A1. Doğruluk.** 8 ağın 200 altın gözleminde skaler ve NEON 0 hata. NEON kapalı döngüsü skalerle 100/100 bölümde
  aynı.
- **A2. Fizik tek adım.** 500 adımın en az 475'i Python'la bit bit aynı (newlib ve glibc farkı seyrek).
- **A3. Kapalı döngü.** Her politikada başarı 100 bölümün en az 95'inde Python'la aynı, ortalama ödül %1 içinde.
  - 64 b8 kartta 97-100/100 başarılı, doğrusal 0/100.
  - 64 b8'de eylem dizisi Python'la birebir olan bölüm sayısı 20 ile 95 arasında.
- **A4. Karar süresi, skaler.**
  - 64 b8: 6,5-8,5 µs.
  - 64x64 b8: 33-41 µs.
  - doğrusal b8: 0,3-0,8 µs.
- **A5. Karar süresi, NEON.**
  - 64 b8: 1,3-2,5 µs.
  - NEON, 960 MAC ve üstü her 8 bitlik ağda skalerden en az 3 kat hızlı.
- **A6. Fizik.**
  - RK4 adımı 3-8 µs.
  - Gözlem + ödül + yükseklik 0,6-2 µs.
  - Kapalı döngüde adım başına toplam: 64 b8 skaler 8-20 µs, NEON 5-14 µs.
- **A7. Kontrol periyoduna oran.** 64 b8 NEON kararı, 100 Hz periyodunun (10 ms) %0,05'inden ve 500 Hz periyodunun
  (2 ms) %0,2'sinden az. Bu durumda karar hızı, dayanıklılık testindeki gecikme ölçütünü etkilemez: uzman 16 ms'ye kadar
  dayanıyor, karar ise mikrosaniye mertebesinde.
