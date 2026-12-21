# ARM'de kapı ağı politikası süresi (19 Kasım 2026)

Program `sw/policy_timing.c`, platform `arty_ps` (bitstream yok), gcc 12.2 `-O2`, Cortex-A9 650 MHz.
Ağ kodu `gen/gen_c.py --prefix` ile üretildi (`gen/out/board/`). Ham çıktı: `results/policy_timing_2026-11-19.txt`.

**Doğruluk:** kartta 200 + 200 altın vektör, 0 hata (puanlar ve eylem). ARM gcc'si GPU makinesindeki gcc ve Python referansıyla aynı sonucu veriyor.

## Süreler (100'lük grup medyanı / 100, ns)

| | CartPole 2×128 (W=2) | Acrobot 2×128 (W=3) |
|---|---|---|
| Termometre (ARM, iki yolda da var) | 818.2 | 1223.3 |
| Ağ, ARM'de C | **643.7** | **535.9** |
| Ağ, FPGA'da: loopback iletişimi (hesap ~10 ns) | **623.1** | **835.4** |
| Gözlemden karar, ARM | 1425.5 | 1709.5 |
| Gözlemden karar, FPGA tahmini (termometre + loopback) | 1441.3 | 2058.7 |

## Ne anlama geliyor (H4)
- Termometre iki yolda da aynı, kıyas ağ kısmında: CartPole 2×128'de ARM 644 ns, FPGA 623 ns. **Kesişim tam bu boyutta.**
  Acrobot 2×128'de ARM 536 ns ile FPGA'dan (835 ns, bir kelime fazla yazma) hızlı.
- FPGA'nın süresi ağ boyutundan neredeyse bağımsız (tek okumada hazır); ARM'in süresi kapı sayısıyla büyür.
  Bu yüzden 512 ve 1024 genişlikli ağlarda FPGA'nın önde olması beklenir; 2×16–2×64 ağlarda ARM önde olmalı.
- Termometre kararın %57–72'si. Kıyası değiştirmez ama mutlak süreyi belirler; eşikler sıralı olduğundan
  ikili arama ya da tamsayı karşılaştırmayla hızlandırılabilir (aynı bitleri vermesi altın vektörle sınanır).

## Not
- Ağ süresi veri bağımsız (dallanmasız düz kod): tek ölçümle grup ölçümü arasındaki fark ≈ zamanlayıcı yükü (27 ns).
- FPGA tahmini, gerçek kapı ağı IP'si kartta ölçülünce (M2) gerçek değerle değiştirilecek.
