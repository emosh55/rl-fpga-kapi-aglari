# HIL tahmini: CartPole kapalı döngü kartta (kart koşusundan ÖNCE yazıldı, 2026-11-20)

Bu dosya `hil_cartpole` kartta koşmadan önce commit edildi ve sonradan değiştirilmeyecek. Sonuçlar docs/hil_sonuc.md'ye yazılacak.

Kurulum: fizik ARM'da (sw/hil_fizik.h, double, gymnasium 1.x CartPole adımıyla aynı işlem sırası), karar FPGA'da
(M2 IP'si cp 2x128 t8 s0 @0x43C00000, sayım termometresi). Platform arty_gn, -O2, libm (newlib) bağlı.
Test tohumları 20000-20099. Beklenen ödüller gymnasium + Python referansıyla üretildi (gen/gen_hil.py), ortalaması 476.82
ve pilot test_R ile aynı. Python'daki fizik eşi gymnasium ile 47682 adımın hepsinde bit bit aynı.
Bilgisayarda (glibc, -ffp-contract=off) C programı 100 bölümün hepsinde aynı ödülü verdi.

## Doğruluk
- FPGA modu: 100 bölümün hepsinde ödül beklenenle aynı, ortalama 476.82; her adımda FPGA kararı = ARM kararı.
- ARM modu: aynı.
- Risk: kartta cos/sin newlib'den geliyor, bilgisayarda ise glibc/numpy'den. Son bitte fark çıkarsa birkaç bölümün
  yörüngesi ayrılabilir. Bu olursa hata FPGA'ya değil fiziğe aittir: iki modda da aynı bölümler, aynı şekilde farklı çıkar
  ve "FPGA != ARM" sayısı 0 kalır.

## Süre (adım başına, gözlem + karar + fizik)
- Yalnızca fizik: 300-900 ns (iki libm çağrısı, üç double bölme).
- FPGA modu: fizik + 880-930 ns (termo_sonuc: FPGA kararı 900.2 ns).
- ARM modu: fizik + 900-940 ns (termo_sonuc: ARM kararı 917.0 ns). FPGA ve ARM modunun farkı %5'ten az.
- Her kararda tek okuma (en_cok_okuma = 1).
