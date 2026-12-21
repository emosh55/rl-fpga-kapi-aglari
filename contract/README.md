# Arayüz sözleşmesi v1

Bu dosya Python referansının, ARM'deki C kodunun ve FPGA'daki VHDL'in aynı ağı birebir aynı yorumlamasını sağlar.
Her değişiklik commit ile yapılır ve altın test vektörleri yeniden üretilir. Hafta sonunda iki kişi de okur ve
`contract-v1` etiketiyle dondurulur. Taslak işaretli maddeleri donanım tarafı onaylar.

## 1. Termometre
- Gözlem önce float32'ye çevrilir (C'de fizik double ile hesaplanır, kodlamadan hemen önce `(float)` yapılır).
- Her boyut için float32 eşiklerle `x > t` karşılaştırılır (eşitlik 0 verir).
- Eşik sayısı dosyadan okunur (`data/thresholds_<görev>_k<K>.json`), koda sabit yazılmaz. Şu an K = 16.
- C kodu `-ffast-math` olmadan derlenir. Eşikler C'ye `%.9g` ile yazılır (float32 için birebir geri dönüşür).
- Referans uygulama: `sw/thermo.h`. Python ile eşdeğerliği `train/check_thermo_c.py` sınar (O2, geçti).

## 2. Bit sırası
- Önce boyut, sonra küçükten büyüğe eşikler: `i = d*K + j`.
- i. bit, `i/32`. AXI kelimesinin `i%32`. bitidir (kelime içinde en düşük bit 0).

## 3. Kodlamanın yeri ve kelime sayısı
- Kodlama ARM'de yapılır ve tüm oyuncuların karar süresine dahildir.
- CartPole: 4 × 16 = 64 bit, 2 kelime. Acrobot: 6 × 16 = 96 bit, 3 kelime. Kelime sayıları Tablo 2'ye yazılır.

## 4. Kapı numaraları
Kapı türü 0–15 arası bir sayıdır ve difflogic'in sırasını izler. Kural:

    çıkış = (tür >> (3 - (2*A + B))) & 1

Yani türün 4 biti, yukarıdan aşağı AB = 00, 01, 10, 11 için çıkışlardır.

| Tür | İşlem | 00 | 01 | 10 | 11 |
|----|----|----|----|----|----|
| 0 | 0 | 0 | 0 | 0 | 0 |
| 1 | A and B | 0 | 0 | 0 | 1 |
| 2 | A and not B | 0 | 0 | 1 | 0 |
| 3 | A | 0 | 0 | 1 | 1 |
| 4 | not A and B | 0 | 1 | 0 | 0 |
| 5 | B | 0 | 1 | 0 | 1 |
| 6 | A xor B | 0 | 1 | 1 | 0 |
| 7 | A or B | 0 | 1 | 1 | 1 |
| 8 | not (A or B) | 1 | 0 | 0 | 0 |
| 9 | not (A xor B) | 1 | 0 | 0 | 1 |
| 10 | not B | 1 | 0 | 1 | 0 |
| 11 | A or not B | 1 | 0 | 1 | 1 |
| 12 | not A | 1 | 1 | 0 | 0 |
| 13 | not A or B | 1 | 1 | 0 | 1 |
| 14 | not (A and B) | 1 | 1 | 1 | 0 |
| 15 | 1 | 1 | 1 | 1 | 1 |

Tablo `difflogic/functional.py`'den kopyalandı. 16 kapının hepsi difflogic'in kendi katmanıyla `train/test_gates.py` ile sınanır.
A girişi katmandaki `indices[0]`, B girişi `indices[1]`'dir.

## 5. Çıkış kuralı
- Son katman k = eylem sayısı kadar eşit, ardışık gruba bölünür (grup 0 = ilk `genişlik/k` kapı).
- Bir eylemin puanı kendi grubundaki 1'lerin sayısıdır (tau donanımda yoktur; sıralamayı değiştirmez).
- Eşitlikte en küçük eylem indeksi kazanır.
- Son katman genişliği eylem sayısının katıdır: CartPole 128, 512, 1024; Acrobot 129, 513, 1026.

## 6. Klasik ağ girişi (K-S eğitilince doldurulacak)
Her boyut için ölçek, sabit nokta biçimi (hls4ml'deki `ap_fixed` ile aynı), yuvarlama ve doyurma kuralı.

## 7. Kayıt haritası ve el sıkışma (taslak, donanım onaylayacak)
| Kayıt | Adres ofseti | İçerik |
|----|----|----|
| slv_reg0 … slv_reg(W−1) | 0x00 … | Giriş kelimeleri (CartPole W = 2, Acrobot W = 3) |
| slv_reg4 | 0x10 | Çıkış: bit 31 geçerli biti, bit 1:0 eylem |
| slv_reg5 | 0x14 | PL çevrim sayacı (hesaplamanın sürdüğü saat çevrimi) |
| slv_reg6 | 0x18 | Kapı ağı IP'si: puan 0 (bit 15:0), puan 1 (bit 31:16) — hata ayıklama için ek (taslak, 20.11) |
| slv_reg7 | 0x1C | Kapı ağı IP'si: puan 2 (bit 15:0, Acrobot ve LunarLander), puan 3 (bit 31:16, yalnız LunarLander) — ek (taslak) |

- Yeni giriş yazılınca geçerli biti sıfırlanır; son giriş kelimesinin yazılması hesaplamayı başlatır.
- ARM, geçerli biti 1 olana kadar çıkış kaydını okur ve kaç kez okuduğunu kaydeder.
- Loopback IP aynı haritayı ve protokolü kullanır; eylem yerine giriş kelimesi 0'ın düşük bitlerini döndürür.
- Kapı ağı IP'si (`gen/gen_vhdl.py`) 4 kademeli boru hattıdır: kapılar → 32'lik parça toplamları → grup toplamları →
  eylem; geçerli biti son kelimeden 4 çevrim (40 ns) sonra 1 olur ve sayaç 4 gösterir (2×1024 100 MHz'e ancak böyle yetişti). GHDL testbench'i: `gen/check_vhdl.py`.

## 8. Zamanlama kuralı
Ölçülen her aralık bir okumayla kapanır; hiçbir AXI yazması tek başına zamanlanmaz.

## 9. Altın test vektörleri (biçim bu hafta, vektörler 2. hafta)
Düz metin, VHDL testbench'inin de okuyabilmesi için. Her satır bir durum:

    <giriş kelimeleri, onaltılık, boşlukla> | <grup puanları, onlu> | <beklenen eylem>
    0000f0f0 00ff0f0f | 41 23 | 0

Dosya adı: `contract/golden_<görev>_<net_id>.txt`. İlk satır `#` ile başlayan bir yorumdur (net_id, commit).

## 10. Ağ dosyası (JSON)
Her eğitilmiş ağ için tek dosya, `data/nets/<görev>_<net_id>.json`. Python referansı, C üreteci ve VHDL üreteci yalnızca bunu okur.

    {
      "schema_version": 1, "task": "CartPole-v1", "net_id": "G-2x128_k16_tau8_s0",
      "encoding": {"obs_dim": 4, "thresholds_per_dim": 16, "thresholds": [[...16 float32...], ...]},
      "layers": [{"width": 128, "gates": [[tür, a, b], ...]}, ...],
      "output": {"num_actions": 2, "group_size": 64, "tie_break": "lowest_index"},
      "provenance": {"commit": "...", "seed": 0, "difflogic_version": "0.1.0 (yamalı)", "tau": 8, "secilen_tur": 0}
    }

`gates` her kapı için `[tür, a, b]`: tür eğitilmiş ağırlıkların argmax'ı, a ve b önceki katmandaki (ilk katmanda termometre bitlerindeki) giriş indeksleri.
Üreten: `train/pilot.py` (`export_contract`).
