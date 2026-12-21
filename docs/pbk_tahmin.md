# Pendubot 8 bit 64, elle yazılmış Verilog çekirdeği kartta: ön tahmin

Yazıldığı an: 2026-11-27 ~09:40 UTC, laptopta Vivado koşusundan ve kart ölçümünden ÖNCE. Bu dosya sonradan
değiştirilmez; sonuç `docs/pbk_sonuc.md`. Plan: `docs/pb_fpga_plan.md`.

## Ne çalışıyor

- Ağ `pendubot_t6_K-64_b8_m_s0` (6 → 64 → 9, 8 bit, 960 MAC).
- Çekirdek `hk_pb_64_v` (`gen/gen_mlp_v.py --g1 2 --p2 4`): 1. katman 32 şerit × 12 çevrim, 2. katman 36 şerit ×
  16 çevrim, şerit başına bir DSP48, toplam 68 DSP. Ağırlıklar sabit (LUT ROM).
- Kabuk `axi_pbk_pb_64_v` (`gen/gen_pbk.py`), @0x43C00000, FCLK0 100 MHz. Kayıt haritası hls4ml çekirdekleriyle
  aynı, argmax PL'de.
- Kart programı `sw/pbk_test.c`, platform arty_pbk, -O2.

## Bulutta sınananlar (bu dosyadan önce)

- Çekirdek tek başına (iverilog), `gen_klasik_c.forward_int`'e karşı: 20.000 rastgele giriş (uç değerler dahil),
  0 hata. Gecikme sabit 38 çevrim.
- Kabukla birlikte (`hw/tb/tb_pbk_pb_64_v.v`, iverilog): 400 altın vektör, 0 hata, PL sayacı 45 çevrim.

## Tahminler

**Vivado (laptop, pbk.tcl)**

- **V1.** xsim'de `tb_pbk_pb_64_v` GECTI (400 vektör, 0 hata, sayaç 45).
- **V2.** DSP sayısı 68 (çekirdekteki bütün çarpımlar DSP48'e gider).
- **V3.** Bütün tasarımın LUT'u 2.500-6.000 (çipin %14-34'ü). Çekirdeğin kendi payı 1.500-4.000.
- **V4.** WNS 100 MHz'de > 0, aralık +1,0 ile +4,5 ns. WHS > 0.
- **V5.** Güvenlik kontrolü GECTI; Vivado güç tahmini 1,38-1,48 W (PS temel 1,371 W).

**Kart (pbk_test)**

- **K1.** 400 altın gözlemde paketleme, FPGA eylemi, 9 puan, ARM skaler ve NEON 0 hata. 10.000 rastgele gözlemde
  FPGA = ARM.
- **K2.** PL sayacı her kararda 45 çevrim. Okuma (yoklama) sayısı 2-4. Önceki IP'lerde hep 1 yoklama vardı;
  burada çekirdek 450 ns sürüyor, bir AXI okuması ~181 ns.
- **K3.** FPGA ağ süresi (hazır kelimelerle, 2 yazma + yoklama): 850-1.150 ns.
- **K4.** FPGA kararı (paketleme dahil, gözlemden eyleme): 1.350-1.850 ns. Paketleme 450-700 ns (H3'te 6 boyutlu
  Acrobot paketlemesi 578 ns).
- **K5.** NEON kararı (aynı ağ) 2.000-2.250 ns (önceki ölçüm 2.105 ns). FPGA NEON'dan 1,1-1,6 kat hızlı.
  ARM skaler (10.720 ns) ile oran 5,5-8.
- **K6.** Kapalı döngü, 100 test bölümü: her adımda FPGA eylemi = ARM skaler eylemi (0 fark), bölüm ödülleri FPGA ve
  ARM döngüsünde bit bit aynı, başarı 99/100 (ARM-only koşusuyla aynı).
- **K7.** Döngü adımı (RK4 + gözlem + karar): FPGA 8,0-10,0 µs, NEON 9,8-10,8 µs (önceki 10,26 µs).

## Karar kuralı

V1-V2 ya da K1 tutmazsa kart ölçümüne geçilmez, önce sebep bulunur. Hız tahminleri (K3-K5, K7) tutmasa da sonuç
raporlanır; tahminle fark ayrı satırda açıklanır.
