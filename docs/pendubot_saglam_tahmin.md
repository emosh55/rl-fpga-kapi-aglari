# Pendubot dayanıklılık testi: ön tahmin

Yazıldığı an: 2026-11-26, koşudan ve bulut doğrulamasından ÖNCE. Bu dosya sonradan değiştirilmez; sonuçlar
`docs/pendubot_sonuc.md` içinde bu maddelerle karşılaştırılır.

## Ne ölçülüyor

RealAIGym yarışmasının Pendubot dayanıklılık ölçütleri (double_pendulum 1e8544e,
`leaderboard/pendubot/robustness_v2/benchmark_controller.py`, `analysis/benchmark.py`, `analysis/benchmark_scores.py`).
Izgaralar, başarı ölçütü ve puanlama yarışmayla aynı:

- Fizik: model_1.0 (Ir, b, cf sıfır), 6 Nm, RK4 dt 0.002, 10 s, x0 = 0, hedef [π, 0, 0, 0].
- Başarı: yalnızca son durum, ε = [0.35, 0.35, 1.0, 1.0] (açılar tepeye sarılarak).
- Altı ölçüt, her biri 0..1:
  1. model: Ir, m1r1, I1, b1, cf1, m2r2, m2, I2, b2, cf2; her biri 21 değer (kütle/atalet ±%25, sönüm ±0.1,
     Coulomb ±0.2, Ir 0..1e-4). Toplam 210 bölüm.
  2. ölçüm gürültüsü: yalnızca hızlarda, σ 0..0.5 (21 değer) × 10 tekrar.
  3. tork gürültüsü: σ 0..1.1 Nm (21 değer) × 10 tekrar.
  4. tork tepkisi: u ← u_önceki + r (u − u_önceki), r 0.1..2.0 (21 değer).
  5. gecikme: konum ve hız, 0..40 ms (21 değer).
  6. darbe: 50 tekrar, eklem başına 3 Gauss tork darbesi (genlik 0.5..5 Nm, σ 0.05..0.1 s).
- Genel puan: altısının ortalaması (yarışmanın `create_leaderboard.py` formülü).
- Kontrol hızı: ana koşu 100 Hz (eğitim ve kart hızı, eylem 5 alt adım tutulur). Ek olarak 500 Hz (paketin yaptığı gibi
  her benzetim adımında çağrı), keşif amaçlı.

Ağlar (6 Nm, her biri 5 tohum): usta (PPO), 8 bit `--olcek max` öğrenciler 16, 32, 64, 16x16, 32x32, 64x64,
float öğrenciler 16, 64, 32x32, doğrusal 8 bit (akıl sağlığı denetimi).

## Tahminler

- **T1 (doğruluk).** Bizim vektörel benzetimimiz paketin kendi benzetimcisiyle, rastgelelik içermeyen bölümlerde
  (model 210 + tepki 21 + gecikme 21) ve aynı rastgele akışla oynatılan gürültülü bölümlerde, başarı sonucunda en az
  %95 aynı çıkar. Fark, kaotik salınımda son bit farklarının büyümesinden gelir.
- **T2.** Ustanın genel puanı (100 Hz) 0.40 ile 0.85 arasında.
- **T3.** Nominalde geçen 8 bit öğrencilerin (64, 32x32, 64x64) tohum ortalaması genel puanı, her grupta ustanınkinin
  en çok 0.10 altında (ya da üstünde).
- **T4.** Aynı boyutta 8 bit ile float öğrenci (64 ve 32x32) arasında tohum ortalaması genel puan farkı en çok 0.05.
- **T5.** Ustada en zayıf ölçüt gecikme; model ölçütü en az 0.6, tork gürültüsü en az 0.7, darbe en çok 0.9.
- **T6.** Doğrusal politika bütün ölçütlerde 0.1'in altında (nominalde de geçmiyor).

500 Hz için tahmin yok (keşif).
