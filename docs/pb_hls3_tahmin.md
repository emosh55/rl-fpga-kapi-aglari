# Pendubot 8 bit 64, hls4ml üçüncü çeşit takımı (dar türler): ön tahmin

Yazıldığı an: 2026-11-27 ~08:35 UTC, laptop koşusundan ÖNCE. Bu dosya sonradan değiştirilmez; sonuç `docs/pb_hls_sonuc.md`.

## Neden

İlk iki takımda (docs/pb_hls_tahmin.md, docs/pb_hls2_tahmin.md) hiçbir çeşit sığmadı. Beş çeşidin hepsi OOC'de 18.354-20.214
LUT tuttu (çipte 17.600). Resource çeşitlerinin WNS'i -0,8 ile -2,3 ns arasındaydı. RF 6'lı çeşitlerde Vitis HLS çöktü.

r24r32'nin HLS raporuna göre LUT kırılımı (HLS tahmini, toplam 28.542; Vivado gerçeği 18.448):
- 1. katman (rf_gt_nin_rem0): 7.446
- ReLU (64 tane, ap_fixed<32,16> → ap_ufixed<8,4,RND,SAT>): 7.631
- 2. katman: 3.087
- kalan yaklaşık 10.000: DATAFLOW süreçleri arasındaki kanallar (64 x 32 bit ara sonuç, çift tampon)

Yani LUT'un büyük kısmını çarpıcılar değil, hls4ml'in varsayılan 32 bitlik ara türü yiyor (ReLU, kanallar, toplayıcılar).

Değişiklik (`gen/hls4ml_cevir.py`, çeşit belirteci `-D`): birikeç ve ara katman çıkışı tam yeten genişlikte. Genişlik,
mutlak değerler toplamından hesaplanıyor (giriş |q| ≤ 128, gizli ≤ 255):
- 1. katman: ap_fixed<16,6>
- 2. katmanın birikeci: ap_fixed<22,12>

Son çıkış yine ap_fixed<32,16> kaldı, kart kabuğu değişmiyor. Kısmi toplamlar da bu sınırın altında, yani sonuç birebir
aynı. Bulutta 5 çeşidin hepsi 10.000 gözlemde birebir.

`-T7`: HLS'e hedef saat 7 ns verilir (daha çok boru hattı aşaması). Vivado yine 10 ns'de ölçülür.

## Çeşitler (laptopta C:\fpga\pb3)

| Çeşit | 1. katman | 2. katman | Tür | HLS saati |
|---|---|---|---|---|
| pb_64_r12r16d | Resource RF 12 | Resource RF 16 | dar | 10 ns |
| pb_64_r12r16dt7 | Resource RF 12 | Resource RF 16 | dar | 7 ns |
| pb_64_r24r32d | Resource RF 24 | Resource RF 32 | dar | 10 ns |
| pb_64_l1r32d | Latency | Resource RF 32 | dar | 10 ns |
| pb_64_d | Latency | Latency | dar | 10 ns |

## Tahminler

- **R1.** Her dar çeşidin LUT'u 32 bitlik karşılığından az: r12r16 20.214, r24r32 18.448, l1r32 18.354, pb_64 20.021.
- **R2.** Resource dar çeşitlerinde düşüş en az %30: r12r16d ≤ 14.150, r24r32d ≤ 12.900.
- **R3.** pb_64_d'de düşüş daha az (%10-25, yani 15.000-18.000 LUT), çünkü orada LUT'un çoğu 960 sabit çarpım. Sığmaz.
- **R4.** Her dar çeşidin WNS'i 32 bitlik karşılığından iyi ya da eşit.
- **R5.** pb_64_r12r16dt7'de WNS > 0 ve HLS gecikmesi r12r16d'den en çok 15 çevrim fazla.
- **R6.** En az bir çeşit sığma kuralını geçer: LUT + 700 ≤ 14.000, DSP ≤ 80, WNS > 0.

Seçim kuralı aynı: sığanlar arasında HLS gecikmesi en düşük olan.
