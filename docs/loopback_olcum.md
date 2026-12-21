# PS–PL iletişim tabanı: AXI-Lite loopback (D6, 2026-11-16)

Kart: Arty Z7-10, CPU0 650 MHz, PL saati FCLK0 100 MHz. Tasarım `hw/d6_loopback.tcl` (iki loopback IP: `lb_w2` 0x43C0_0000, `lb_w3` 0x43C1_0000, AXI Interconnect üzerinden M_AXI_GP0). Program `sw/loopback_test.c`, `-O2`, platform `arty_lb`. Ham çıktı `results/d6_loopback_2026-11-16.txt`, tek tek örnekler `results/loopback_W2.csv` ve `results/loopback_W3.csv` (10.000'er satır).

Güvenlik kontrolü (bitstream öncesi): 0 PL portu, DRC 0 hata, WNS 3,626 ns, WHS 0,039 ns, güç 1,378 W (taban 1,371 W), Tj 40,9 °C. Kaynak: 731 LUT, 1049 FF (çipin yaklaşık %4'ü, çoğu AXI Interconnect).

## Doğruluk

Her IP için 10.000 tur rastgele kelime: geri okuma hatası 0, son kelimeden önce geçerli biti 0, çıkış = geçerli | kelime0[1:0] her turda doğru, PL sayacı her turda 1 çevrim, zaman aşımı 0. Kayıt haritası ve el sıkışma (sözleşme §7) kartta doğrulandı.

## Süreler

"İşlem" = W kelime yaz + çıkış kaydını geçerli bit gelene kadar oku (sözleşme §8: aralık bir okumayla kapanır). Her işlemde çıkış kaydı tek okumada geçerliydi (20.000 işlemin hepsinde okuma sayısı 1).

| Ölçüm | Medyan | En küçük | p99 | En büyük |
|---|---|---|---|---|
| W=2, tek işlem (40 ns zamanlayıcı yükü dahil) | 649,2 ns | 630,8 | 686,2 | 716,9 |
| W=3, tek işlem (40 ns zamanlayıcı yükü dahil) | 849,2 ns | 836,9 | 901,5 | 920,0 |
| W=2, 100'lük grup / 100 | **623,1 ns** | | | |
| W=3, 100'lük grup / 100 | **835,4 ns** | | | |
| Tek AXI okuması, 100'lük grup / 100 | **180,6 ns** | | | |

Grup değerleri zamanlayıcı yükünü 100 işleme yayar; kural gereği (docs/zamanlayici_yuku.md) 400 ns'ye yakın süreler için asıl sayı bunlardır. Tek işlem medyanından 40 ns yük düşülünce W=2 için 609 ns, W=3 için 809 ns çıkıyor; grup değerinden yaklaşık 14 ns düşük, fark grup döngüsünün kendi işinden (dizi indeksi, bölme).

## Yorum

- Bir kelime yazmanın bedeli: 835,4 − 623,1 = **212 ns**. Bir okuma 181 ns. Yazma okumadan pahalı, çünkü PL bölgesi MMU'da strongly-ordered (tanımlayıcı 0x43c00c02): her yazma, B yanıtı dönene kadar bekliyor.
- Basit model: işlem ≈ 212·W + 181 + ~18 ns. W=2: 623 ns, W=3: 835 ns, ikisi de ölçümle tutarlı.
- PL tarafındaki "hesap" 1 çevrim (10 ns); sürenin neredeyse tamamı iletişim. Kapı ağı IP'si birkaç çevrim sürse bile okuma sayısı büyük ihtimalle yine 1 kalır, yani FPGA'daki bir karar yaklaşık **0,62 µs (CartPole) / 0,84 µs (Acrobot)** artı ağın birkaç çevrimi.
- H4 için: ARM'de çalışan kapı ağı bu sürelerden kısa sürerse FPGA'ya gitmek kazandırmaz. Kesişim tahmini için sıradaki ölçüm, `gen_c.py` ile üretilen politikanın ARM'deki süresi.
- Açık: strongly-ordered yerine device bellek özelliğiyle (yazmalar tamponlanır) tekrar ölçmek; plan eleştirisinde önerilmişti.
