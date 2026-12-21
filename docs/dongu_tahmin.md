# Yonga üstü döngü tahmini (kart koşusundan ÖNCE yazıldı, 2026-11-24)

Bu dosya kart koşusundan sonra değiştirilmez. Sonuç docs/dongu_sonuc.md'ye yazılır ve buna göre değerlendirilir.

## Kurulum
- **IP:** gen/gen_dongu.py. CartPole fiziği, termometre, kapı ağı ve bölüm denetçisi PL'de. ARM yalnızca başlangıç
  durumunu yazar, başlatır ve bölüm bitince sonucu okur (adım başına ARM yok).
- **Fizik:** gen/fizik_sabit.py, Q8.24 sabit nokta, yalnızca çarpma ve toplama (sin/cos ve bölme polinomla).
  Python modelinin tek adım hatası, gymnasium'un float64 adımına göre en çok 1,4 LSB (8,6e-8), 3077 durumda.
- **Ağlar:**
  - 2x32 t3 s0: yeten en küçük ağ;
  - 2x128 t8 s0: M2 ve HIL ağı.
- **Adım:** 37 çevrim (100 MHz'te 370 ns), 4 boru hatlı 32x32 çarpma birimi.
  - Karar (termometre, kapı katmanları, toplamlar, eylem) 5 çevrim. Fizik eylemden bağımsız işlemlerle paralel başlar,
    karar adım süresine eklenmez.
- **Platform:** arty_dg, -O2. Bölümler: test tohumları 20000-20099 ve 20 zorlayıcı rastgele başlangıç.
- **Bulutta önceden doğrulandı:**
  - GHDL: 2 x 120 bölüm, IP = Python modeli (adım, düştü, son durum, eylem günlüğü, çevrim);
  - ARM C (dongu_fizik.h + ağ C'si): bilgisayarda ve qemu-arm'da 2 x 120 bölüm bit bit aynı.

## Doğruluk (geçme koşulu)
1. İki IP'de 120 bölümün hepsinde adım sayısı, düştü biti, son durum (4 x 32 bit) ve 512 bitlik eylem günlüğü Python
   modeliyle bit bit aynı.
2. PL çevrim sayacı her bölümde tam adım x 37.
3. ARM'daki aynı döngü de 120 bölümün hepsinde bit bit aynı.
4. Ödül, test bölümlerinde ortalama: 2x32 için 499.64, 2x128 için 477.94 (Python modeli; float64 fizikle 500.00 ve 476.82).

## Süre (adım başına, 100 test bölümü)
| Ölçüm | Tahmin | Gerekçe |
|---|---|---|
| PL çevrim / adım | tam 37.00 | Tasarım gereği sabit |
| PL, ARM'dan ölçülen ns / adım | 370-380 | Bölüm başına 5 yazma + yoklama + bir okuma (~2-4 µs), ~480-500 adıma bölünür |
| ARM, aynı sabit noktalı döngü, 2x32 | 550-800 | Fizik ~300 ns (24 adet 32x32→64 çarpma) + termometre ~100-200 ns (64 karşılaştırma) + ağ ~170 ns (63 kapı x 2,7 ns) |
| ARM, aynı döngü, 2x128 | 950-1350 | Ağ ~660 ns (245 kapı) |
| ARM, yalnızca fizik | 250-400 | Aynı yörünge, kayıtlı eylemlerle |

Yön tahminleri:
1. PL döngüsü, kartta şimdiye kadar ölçülen her CartPole döngüsünden hızlı:
   - HIL (fizik ARM'da, karar FPGA'da): 1362 ns;
   - en hızlı ARM döngüsü (float doğrusal politika): 621 ns.
2. 2x32 ile 2x128'in PL adım süresi aynı (37 çevrim). ARM'da 2x128, 2x32'den en az 300 ns yavaş.

## Kaynak ve güvenlik
- **DSP:** IP başına 16 (4 birim x 4), toplam 32 / 80.
- **LUT:** IP başına 1.500-3.000, toplam 2,5-6 bin / 17.600.
- **Zamanlama:** 100 MHz'te WNS ≥ 0.
  - Risk: 32x32 çarpmada yalnızca iki kayıt kademesi var.
  - Tutmazsa çarpma gecikmesi 5'e çıkarılır (adım ~48 çevrim) ve tahmin buna göre yeniden yazılmaz, sapma olarak raporlanır.
- **Güç:** tabandan (1,371 W) en çok 0,15 W fazla.
