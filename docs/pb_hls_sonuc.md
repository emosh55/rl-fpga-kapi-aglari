# Pendubot 8 bit 64 nöronlu ağ, hls4ml çekirdekleri: sentez sonucu (2026-11-27)

Ağ `pendubot_t6_K-64_b8_m_s0` (6 → 64 → 9, 8 bit, 960 MAC). Laptopta Vitis HLS 2024.1 C sentezi, ardından Vivado
2024.1 OOC sentezi. Ayarlar: xc7z010clg400-1, 10 ns. Çip: 17.600 LUT, 80 DSP. Ön tahminler koşulardan önce kaydedildi
ve değiştirilmedi:
- 1. takım: docs/pb_hls_tahmin.md (9b75261)
- 2. takım: docs/pb_hls2_tahmin.md (1090a97)
- 3. takım: docs/pb_hls3_tahmin.md (0e6666a)

Bütün çeşitler bulutta hls4ml C benzetiminde 10.000 gözlemde tamsayı başvurusuyla birebir.

Sığma kuralı: çekirdek LUT + 700 ≤ 14.000, DSP ≤ 80, OOC WNS > 0. Sığanlar arasında HLS gecikmesi en düşük olan seçilir.

## 1. ve 2. takım: hiçbiri sığmadı

| Çeşit | 1. katman | 2. katman | LUT | FF | DSP | BRAM | WNS (ns) | Gecikme (çevrim) | II |
|---|---|---|---|---|---|---|---|---|---|
| pb_64 | Latency | Latency | 20.021 | 12.786 | 0 | 0 | +0,422 | 13 | 1 |
| pb_64_l1r16 | Latency | Resource 16 | 19.773 | 12.133 | 0 | 3,5 | -0,831 | 24 | 16 |
| pb_64_l1r32 | Latency | Resource 32 | 18.354 | 11.969 | 0 | 2 | -0,832 | 40 | 32 |
| pb_64_r12r16 | Resource 12 | Resource 16 | 20.214 | 13.672 | 0 | 7 | -0,985 | 37 | 16 |
| pb_64_r24r32 | Resource 24 | Resource 32 | 18.448 | 14.955 | 0 | 4 | -2,295 | 65 | 32 |
| pb_64_r6r8, r6r16, r6r32 | Resource 6 | Resource 8/16/32 | Vitis HLS çöktü | | | | | | |

- Çeşitlerin hepsi 18.354 ile 20.214 LUT arasında. Çarpıcı sayısı 16 kat değiştiği halde LUT neredeyse aynı kalıyor.
  Hiçbirinde DSP kullanılmadı.
- 1. katmanı RF 6 olan üç çeşitte Vitis HLS hata satırı yazmadan durdu. Günlükler farklı yerlerde kesiliyor:
  "Balancing expressions" ve ReLU'nun "if-conversion" adımı. Bu, aracın kendisinin çöktüğünü gösteriyor.
- 1. takımın OOC koşusu r12r16'dan sonra yanlışlıkla Ctrl+C ile kesildi. Kalan iki çeşit (l1r16, pb_64) ayrıca
  çalıştırıldı. Her çeşit tek başına sentezlendiği için bu, sonuçları etkilemiyor.

### LUT'u ne yiyor

r24r32'nin HLS raporunda modül başına LUT (HLS tahmini, toplam 28.542; Vivado'nun gerçeği 18.448):

| Modül | LUT (HLS tahmini) |
|---|---|
| 1. katman (`dense_resource_rf_gt_nin_rem0`) | 7.446 |
| ReLU (64 tane, ap_fixed<32,16> → ap_ufixed<8,4,RND,SAT>) | 7.631 |
| 2. katman (`dense_resource_rf_leq_nin`) | 3.087 |
| Kalan (DATAFLOW kanalları, 64 x 32 bit ara sonuç çift tampon) | ~10.400 |

LUT'un çoğu çarpıcılarda değil. hls4ml'in varsayılan 32 bitlik ara türü ReLU'yu ve katmanlar arası tamponları
büyütüyor. Oysa 1. katmanın sonucu tam olarak 16 bite sığıyor.

### Ön tahminlerin değerlendirmesi

| | Tahmin | Sonuç | Durum |
|---|---|---|---|
| P1 | 5 HLS tamamlanır, hepsinde WNS > 0 | r6r8 çöktü, WNS > 0 yalnızca pb_64'te | TUTMADI |
| P2 | pb_64 15.000-25.000 LUT, sığmaz | 20.021 | TUTTU |
| P3 | Resource'ta LUT + 60·DSP, RF arttıkça düşer | r12r16 20.214 > r24r32 18.448; r6r8 yok | KISMEN |
| P4 | En az bir Resource çeşidi < 8.000 LUT | en küçüğü 18.448 | TUTMADI |
| P5 | Gecikme pb_64 8-15 (II 1); r12r16 28-48, r24r32 56-76; II en büyük RF ile +2 arası | 13 (II 1); 37 (II 16); 65 (II 32) | TUTTU |
| P6 | Seçilen çeşit l1r16 ya da r6r8 | hiçbiri sığmadı | TUTMADI |
| Q1 | r6r32 ve r6r16 < 10.100 LUT (toplayıcı indeksi varsayımı) | ikisi de HLS'te çöktü; l1r32 (1. katman Latency) yine 18.354 | TUTMADI (varsayım yanlış) |
| Q2 | r6r32 4.000-9.000 LUT, WNS > 0 | HLS çöktü | TUTMADI |
| Q3 | r6r16 5.000-10.000 LUT, WNS > 0 | HLS çöktü | TUTMADI |
| Q4 | l1r32 8.000-14.000 LUT; gecikme 36-46, II 32-34 | 18.354; 40, II 32 | KISMEN (gecikme tuttu) |
| Q5 | Üç çeşitten en az biri sığar | hiçbiri | TUTMADI |
| Q6 | r6r32 ve r6r16'nın HLS'i tamamlanır | ikisi de çöktü | TUTMADI |

Gecikme tahminleri tuttu, kaynak tahminleri tutmadı. Kaynak tahminleri çarpıcı sayısına dayanıyordu, ama asıl maliyet
32 bitlik ara türdeydi.

## 3. takım: dar ara türler (`-D`), biri HLS saati 7 ns (`-T7`)

| Çeşit | LUT | FF | DSP | BRAM | WNS (ns) | Gecikme (çevrim) | II | 32 bitlik karşılığı (LUT / WNS) |
|---|---|---|---|---|---|---|---|---|
| pb_64_r12r16d | 15.690 | 10.421 | 0 | 7 | -1,764 | 38 | 16 | 20.214 / -0,985 |
| pb_64_r12r16dt7 | 14.490 | 12.105 | 28 | 7 | -3,160 | 40 | 16 | – |
| pb_64_r24r32d | 10.806 | 10.063 | 0 | 4 | -1,074 | 65 | 32 | 18.448 / -2,295 |
| pb_64_l1r32d | 15.812 | 10.215 | 0 | 2 | -0,818 | 41 | 32 | 18.354 / -0,832 |
| pb_64_d | 19.312 | 11.565 | 0 | 0 | +0,423 | 11 | 1 | 20.021 / +0,422 |

- Dar türler LUT'u düşürdü: r24r32'de %41, r12r16'da %22, l1r32'de %14, tam paralelde (Latency) yalnızca %3,5.
- Sığma kuralını yine hiçbiri geçmedi. r24r32d LUT'ta sığıyor (10.806 + 700 ≤ 14.000), ama zamanlamada kalıyor
  (WNS -1,07 ns, yani yaklaşık 90 MHz). Zamanlaması tutan tek çeşit tam paralel olanı, o da LUT'ta sığmıyor.
- `-T7` beklenenin tersini yaptı. HLS 7 ns hedefini tutturamadı (tahmini saat 9,13 ns), WNS -3,16 ns'ye kötüleşti.
  28 DSP kullanan tek çeşit bu.

| | Tahmin | Sonuç | Durum |
|---|---|---|---|
| R1 | Her dar çeşit 32 bitlik karşılığından az LUT | 4/4 | TUTTU |
| R2 | Resource dar çeşitlerinde düşüş ≥ %30 | r24r32d %41, r12r16d %22 | KISMEN |
| R3 | pb_64_d 15.000-18.000 LUT | 19.312 | TUTMADI |
| R4 | Her dar çeşidin WNS'i karşılığından iyi ya da eşit | r12r16d kötüleşti (-0,985 → -1,764) | TUTMADI |
| R5 | r12r16dt7 WNS > 0 | -3,16 | TUTMADI |
| R6 | En az biri sığma kuralını geçer | hiçbiri | TUTMADI |

## Sonuç ve sıradaki adım

hls4ml 1.3.0 (Vitis HLS 2024.1) ile 960 MAC'lık 8 bit MLP, XC7Z010'da 100 MHz'de sığma kuralını 13 çeşidin hiçbirinde
geçmedi. Ya LUT sığmıyor ya zamanlama tutmuyor, ya da HLS çöküyor. B planı: elle yazılmış Verilog çekirdeği
(`gen/gen_mlp_v.py`, `hw/ip/pbv/hk_pb_64_v.v`). Çarpmalar DSP48'de, 32 + 36 şerit, 68 DSP, gecikme 38 çevrim.
hls4ml çekirdeğiyle aynı portları kullanıyor. Bulutta doğrulandı:
- çekirdek tek başına: 500 + 300 girişte 0 hata (uç değerler dahil)
- AXI kabuğuyla birlikte (`tb_pbk_pb_64_v`): 400 altın vektörde 0 hata, PL sayacı 45 çevrim

Vivado'da henüz sentezlenmedi.
