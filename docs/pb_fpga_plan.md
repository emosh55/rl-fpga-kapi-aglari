# Pendubot 8 bit ağını karta sığdırma: araştırma ve önerilen plan (2026-11-27)

Yazıldığı an: 2026-11-27 ~09:10 UTC. Laptopta yeni adım verilmeden önce yazıldı.

## 1. Sorun ne, ne değil

- Ağ `pendubot_t6_K-64_b8_m_s0`: 6 → 64 (ReLU) → 9, 8 bit, 960 MAC. Çip XC7Z010: 17.600 LUT, 80 DSP, 60 BRAM36.
- hls4ml 1.3.0 + Vitis HLS 2024.1 ile 13 çeşit denendi (docs/pb_hls_sonuc.md). Hiçbiri sığma kuralını geçmedi:
  ya LUT taşıyor (18-20 bin), ya zamanlama tutmuyor (WNS < 0), ya HLS çöküyor (RF 6).
- Hız kontrol için sorun değil: ARM NEON kararı 2,11 µs, 100 Hz periyodun %0,02'si (docs/pb_arm_sonuc.md).
  FPGA'nın burada sorusu H4: aynı ağ için FPGA mı ARM mı daha hızlı karar veriyor. Yani FPGA çekirdeğine
  kontrol için değil, karşılaştırmanın dürüst ölçümü için ihtiyaç var.

## 2. Neden DSP neredeyse hiç kullanılmadı (13 çeşitten yalnızca dt7'de 28 DSP), neden LUT taştı

- Vitis HLS ve hls4ml dar çarpmaları LUT'a koyuyor. Kaynak [3]: "multipliers on 12 and fewer bits get mapped on
  LUTs rather than the scarcer DSPs". Bizim çarpmalar 8x8 bit, ayrıca Latency stratejisinde ağırlıklar sabit,
  bu yüzden sabitle çarpma kaydır-topla olarak LUT'a gidiyor. [3]'te Arty A7'ye DSP kullandırmak için 10-16 bit
  seçilmiş.
- DSP'yi `#pragma HLS bind_op op=mul impl=dsp` ile zorlamak mümkün [5], ama sorunu çözmez: r12r16dt7'de 28 DSP
  kullanıldığı halde LUT 14.490 kaldı. LUT'un çoğu çarpıcılarda değil, hls4ml'in ara türlerinde, ReLU'da ve
  DATAFLOW kanallarında (r24r32 kırılımı, docs/pb_hls_sonuc.md).
- Literatürde de aynı tablo var: hls4ml küçük cihazda ya tam paralel (RF 1) çalışıp cihazı dolduruyor [3], ya da
  büyük ağlarda RF ve katman başına hassasiyetle zor sığıyor [4]. Gecikmesi en düşük ağ çıkarımı örneği [2]
  (48 ns) ağı katman katman boru hattına yerleştiren özel bir tasarım.

Sonuç: hls4ml'i daha fazla kurcalamak (RF, tür, saat) bizi yeni bir yere götürmüyor. 13 çeşidin sonucu raporda
"otomatik araçla sığmadı" bulgusu olarak kalır.

## 3. Seçenekler

| Seçenek | Artı | Eksi | Karar |
|---|---|---|---|
| A. Elle yazılmış Verilog çekirdek (gen/gen_mlp_v.py, d877db2) | 68 DSP, birkaç bin LUT bekleniyor, 100 MHz kolay (DSP48E1 kayıtlı), bulutta 0 hata, kabuk ve kart programı aynı | Elle tasarım, raporda gerekçe ister | **ÖNERİLEN** |
| B. hls4ml r24r32d'yi düşük saatte (≈ 83 MHz) çalıştırmak | Araç akışı korunur | FCLK0 değişirse önceki bütün AXI ölçümleri (100 MHz) karşılaştırılamaz; ayrı saat ise CDC ister; 10.806 LUT, 65 çevrim | Hayır |
| C. hls4ml + bind_op ile DSP zorlama | Hakem sorusuna cevap | §2: LUT sorunu ara türlerde, büyük olasılıkla yine sığmaz | Yalnızca raporda gerekçe |
| D. FINN / Brevitas akışı [6] | MVAU katlama, küçük cihaz desteği | Yeni araç zinciri (Linux, Docker), günler sürer | Hayır, gelecek çalışma |
| E. İki 8 bit çarpımı bir DSP'de paketleme [7] | DSP yarıya iner | DSP48E2 için anlatılmış, bizim DSP48E1; 68 ≤ 80 olduğu için gerek yok | Hayır |

## 4. Önerilen plan (A)

Saat 100 MHz kalır, bütün eski ölçümlerle karşılaştırılabilir.

1. **Ön tahmin (bulut).** docs/pbk_tahmin.md: LUT, DSP = 68, WNS > 0, PL sayacı 45 çevrim, kartta karar süresi
   (paketleme + AXI + çekirdek) ve NEON 2,11 µs ile oran. Laptop koşusundan önce push edilir.
2. **Laptop, tek koşu (Vivado -mode tcl).** pbk.tcl çekirdeği hk_pb_64_v ile kurar: gerçek çekirdekle xsim
   (altın vektörler), BD, sentez, yerleştirme. Ardından guvenlik_kontrol.tcl, sonra pbkb_bitstream.tcl. Her
   komuttan önce açık proje ve tasarım durumu kontrol edilir.
3. **Kart.** Vitis platform arty_pbk, uygulama pbk_test (-O2): 200 altın + 10.000 rastgele FPGA = ARM, karar
   süresi kırılımı (paketleme, yazma, çekirdek, okuma) ve NEON ile karşılaştırma.
4. **Kapalı döngü (kart).** Pendubot 100 bölüm, FPGA modunda, her adımda ARM ile çapraz denetim (CartPole HIL'deki
   gibi). 99/100 başarı (ARM sonucu) tekrar edilmeli.
5. **Gürbüz ağ (GPU makinesi sırasının sonucuna göre).** En küçük gürbüz 8 bit ağ 64'ten büyük çıkarsa (96, 128, 48x48,
   64x32) üreteç ona genişletilir: iki gizli katman ve ağırlıklar BRAM'de. Aynı DSP bütçesiyle zaman paylaşımı
   artar, gecikme büyür. 3024 MAC'ta bile 80 DSP ile yaklaşık 40-60 çevrim bekleniyor.

Geri dönüş planı: Vivado'da çekirdek 100 MHz'i tutmazsa çarpım ile toplama arasına bir boru hattı kaydı eklenir
(gecikme +1-2 çevrim). DSP çıkarımı rapordan kontrol edilir (DSP = 68 olmalı).

## 5. Gözden kaçmaması gerekenler

- **Adalet.** Elle yazılmış RTL, elle yazılmış NEON koduyla karşılaştırılıyor; ikisi de en iyi çaba. hls4ml
  sonucu ayrı satırda "otomatik araç" olarak raporlanır.
- **Paketleme süresi.** H3'te ARM'daki float → int8 paketleme FPGA kararının büyük kısmıydı (327-761 ns,
  docs/hk_sonuc.md). NEON 2,11 µs içinde de aynı nicemleme var. Karşılaştırmada ikisi de gözlemden eyleme ölçülür.
- **Beklenen sonuç başabaş.** Kaba tahmin: paketleme ~0,5 + AXI ~0,6 + çekirdek ~0,45 µs ≈ 1,5-1,7 µs, NEON 2,11
  µs. FPGA yaklaşık 1,3 kat önde olabilir, ama ölçmeden söylenemez. 64x64 ağda (NEON 6,62 µs) fark büyür.
- **Yuvarlama ve doyma.** ReLU ap_ufixed<8,4,AP_RND,AP_SAT>: çekirdek `(acc + 32) >> 6`, 255'te doyum.
  Birebirlik bulutta 800 + 400 vektörde doğrulandı; kartta 10.000 rastgele ile tekrar edilecek.
- **Eski ölçümlerle aynı ayar.** FCLK0 100 MHz, strongly-ordered eşleme, -O2, aynı zamanlayıcı yöntemi.
- **Güç.** guvenlik_kontrol.tcl (Vivado tahmini); ölçer yok, rapor tahmin kullanıyor.
- **500 Hz ve gürbüzlük.** Bunlar çekirdeğin değil eğitimin sorunu (GPU makinesinde sürüyor). Çekirdek ağdan bağımsız
  üretildiği için sonuç hangi ağı gösterirse o karta konur.

## Kaynaklar

1. Duarte vd., "Fast inference of deep neural networks in FPGAs for particle physics", JINST 13 P07027 (2018),
   arXiv:1804.06913 (hls4ml).
2. Reuer vd., "Realizing a deep reinforcement learning agent for real-time quantum feedback", Nature
   Communications (2023), doi:10.1038/s41467-023-42901-3, arXiv:2210.16715. Ağ çıkarımı 48 ns, toplam geri besleme
   451 ns.
3. "Neural network accelerator for quantum control", arXiv:2208.02645. hls4ml, Arty A7-100T'de %99 DSP, 175 ns;
   12 bit ve altı çarpmalar LUT'a gidiyor.
4. "ML-based Real-Time Control at the Edge: An Approach Using hls4ml", arXiv:2311.05716. Arria 10 SoC; tek tip
   18 bit %115 ALUT ile sığmadı, katman başına hassasiyetle %31.
5. AMD UG1399 Vitis HLS, "pragma HLS bind_op" (op=mul impl=dsp|fabric).
6. Umuroglu vd., "FINN: A Framework for Fast, Scalable Binarized Neural Network Inference", FPGA 2017;
   Blott vd., "FINN-R", ACM TRETS 2018.
7. Xilinx WP486, "Deep Learning with INT8 Optimization on Xilinx Devices" (2016); Sommer vd., "DSP-Packing",
   arXiv:2203.11028.
8. St. John vd., "Real-time Artificial Intelligence for Accelerator Control: A Study at the Fermilab Booster",
   arXiv:2011.07371 (SoC FPGA üzerinde hls4ml ile kontrol ağı).

## 6. Güç ve enerji ölçümü (USB güç ölçer)

Şu an raporda yalnızca Vivado tahmini var (çip, ör. 1,371 W temel, çekirdekler +0,03-0,08 W). Kartta akım
algılayıcı yok [9]. Kart laptopun USB'sinden (J14, JP5 = USB) besleniyor, yani gerçek ölçüm için tek yol USB
hattına seri bir ölçer.

**Ölçer önerisi: FNIRSI FNB58** [10, 11]. USB-A, Type-C ve micro-USB girişli; 4-28 V, 0-7 A; kayıt 2-100 örnek/s;
micro-USB üzerinden PC'ye bağlanıp eğri kaydediyor (Bluetooth'lu sürümü de var). Bağımsız bir denemede ~17 mA'lik
yükü doğru okumuş, ucuz iki ölçer aynı yükte 0,00 A göstermiş [12]. Bizim kart USB'den en çok 0,5 A çekebiliyor [9],
yani aralık rahat.

**Bağlantı:** laptop USB → ölçer girişi → ölçer çıkışı → kartın micro-USB kablosu (J14). Ölçerin kendi micro-USB'si
kayıt için laptopa ikinci kabloyla. Dikkat: J14 aynı zamanda JTAG ve seri port. Ölçer veri hatlarını geçirmeli;
ilk denemede kartın Vivado'da ve COM5'te göründüğü kontrol edilir. Görünmezse bitstream ve program önce yüklenir,
ölçüm sırasında JTAG kullanılmaz.

**Neyi ölçeriz (kart girişi, 5 V hattı, çipin değil bütün kartın gücü):**

| Mod | Ne çalışıyor |
|---|---|
| M0 | Bitstream yok, ARM boşta (döngüde bekliyor) |
| M1 | M0 + ARM `wfi` ile uyuyor (uyumanın kazancı) |
| M2 | Bitstream yüklü, PL boşta |
| M3 | ARM NEON karar döngüsü, durmadan |
| M4 | FPGA karar döngüsü, durmadan (ARM paketleyip bekliyor) |
| M5 | Gerçekçi: 100 Hz kontrol döngüsü, kararlar arası ARM `wfi` |

Her mod 60 s, üç tekrar, modlar karışık sırada. Ortalama güç ve standart sapma. Sonuçlar:
- karar başına sistem enerjisi = P_mod × t_karar (M3, M4),
- karar başına ek enerji = (P_mod − P_M2) × t_karar,
- 100 Hz'de ortalama güç (M5): burada politika seçimi neredeyse fark yaratmamalı, çünkü karar periyodun %0,02'si.
  Bu da dürüst bir bulgu: düşük hızlı kontrolde enerjiyi kartın sabit gücü belirliyor.

Ön tahmin ölçümden önce yazılır (ayrı dosya). Vivado tahmini (çip) ile ölçülen fark (kart) yan yana raporlanır.
Ölçer yoksa bu bölüm "gelecek çalışma" olarak kalır, plan değişmez.

9. Digilent, "Arty Z7 Reference Manual", Power Supplies (J14 USB, en çok 0,5 A; J18 7-15 V; JP5).
10. FNIRSI FNB58 ürün sayfası, fnirsi.com/products/fnb58.
11. Elektor, "FNIRSI FNB58 review".
12. element14 Community, "Before I trust the numbers: comparing three USB testers (Tenma 72-13540, FNIRSI FNB58,
    KEWEISI KWS-10VA)".
