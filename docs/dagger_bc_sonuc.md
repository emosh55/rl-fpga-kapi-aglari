# DAgger kontrolü: Pendubot'ta DAgger, eşit güncellemeli BC'ye karşı

Koşu: GPU makinesi, 2026-12-03 ~06:45-06:50 UTC (`bash train/dagger_bc.sh`). Sonuçlar 01b3220. Şekil bulutta çizildi
(GPU makinesindeki ortamda matplotlib yok): `python analysis/dagger_bc.py` → `figs/dagger_bc.png/.svg`, özet
`results/dagger_bc_ozet.txt`, ham çıktı `results/dagger_bc.out`.

## Soru

Dış değerlendirmenin (2026-12-02) ikinci önceliği: Pendubot öğrencilerinin başarısı DAgger'ın topladığı yeni
durumlardan mı geliyor, yoksa yalnızca toplam güncelleme sayısının artmasından mı?

## Düzen

- Görev Pendubot 6 Nm (100 Hz), uzman `ppo_pendubot_t6_s0`. Ağlar: 8 bit MLP 64 (960 MAC, `--olcek max`; FPGA'da
  koşan ağ) ve float MLP 16 (240 MAC). Tohum 0-4.
- DAgger kolu: mevcut koşular (`results/klasik_pendubot_t6_K-<ağ>_s<t>.json`), yeniden koşulmadı.
- BC kolu (`train/klasik.py --bc_esit`): aynı mimari, tohum, öğrenme oranı, yığın ve tur düzeni (5 tur × 5000
  güncelleme). Tek fark: tur > 0'da yeni durum eklenmez, veri uzmanın 50.000 durumunda kalır. En iyi tur aynı seçim
  kümesiyle (10000-10099) seçilir, test 20000-20099.

## Koşudan önceki beklenti

45ac760 commit iletisinde, koşudan önce: eşit güncellemeli BC iki ağda da test ortalaması < 0,70 ve en çok 1/5 tohum
0,90'ı geçer; DAgger 0,975 / 0,979, 5/5. **Tuttu** (ikisi de).

## Sonuç

| Ağ | Kol | Test ort. | En düşük | Geçen (≥ 0,90) | Seçim ort., tur 0 → 4 |
|---|---|---|---|---|---|
| 8 bit MLP 64 | DAgger | **0,975** | 0,953 | **5/5** | 0,328 → 0,977 |
| 8 bit MLP 64 | BC | 0,450 | 0,402 | 0/5 | 0,348 → 0,433 |
| float MLP 16 | DAgger | **0,979** | 0,945 | **5/5** | 0,158 → 0,980 |
| float MLP 16 | BC | 0,259 | 0,173 | 0/5 | 0,158 → 0,199 |

- Fark (test ortalaması, DAgger − BC): 8 bit 64'te +0,525, float 16'da +0,720. Hiçbir BC tohumu 0,49'u geçmiyor.
- BC'de aynı veride güncelleme sayısını beş katına çıkarmak seçim puanını yükseltmiyor: 8 bit 64'te tur 1-3
  boyunca düşüyor (0,348 → 0,262), son turda 0,433; float 16'da 0,11-0,20 arasında kalıyor. DAgger'da puan her
  turda artıyor ve iki ağda da 3. turda 0,90'ı geçiyor.
- Yani Pendubot'ta öğrencinin başarısını DAgger'ın eklediği durumlar sağlıyor, eğitim bütçesi değil.

## Not: 8 bit ağda tur 0 birebir aynı değil

İki kolun tur 0'ı aynı eğitimdir. Float 16'da (GPU) 5/5 tohumda birebir aynı çıktı. 8 bit 64'te (işlemci) 0/5:
bu koşu `OMP_NUM_THREADS=2` ile koştu, özgün koşular büyük olasılıkla 1 iş parçacığıyla (`train/pendubot_olcek.sh`)
koşmuştu; işlemcide toplama sırası değişince sonuç son bitlerde ayrılır. Bu sebep ölçülmedi. Tur 0 seçim
ortalamaları yakın (DAgger kolu 0,328, BC kolu 0,348, tohum aralıkları örtüşüyor), sonucu değiştirmiyor.

![DAgger ve BC](../figs/dagger_bc.png)
