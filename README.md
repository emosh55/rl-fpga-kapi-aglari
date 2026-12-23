# Gömülü RL Kontrolünde ARM–FPGA Ödünleşimi

Afyon Kocatepe Üniversitesi Bilgisayar Mühendisliği Bölümü Derin Öğrenme Ders Projesi (Aralık 2026).
Hazırlayanlar: Mert KAYADELEN, Muhammed Emre GÖKDEMİR.

Bu depo, tezdeki bütün sayıları üreten kodu, eğitilmiş ağları, kart programlarını, ham ölçümleri ve ölçümlerden
önce yazılmış tahmin belgelerini içerir.

## Soru

Pekiştirmeli öğrenmeyle (PPO) eğitilmiş bir kontrol politikası, Zynq-7010 yongasında ARM işlemcide mi yoksa FPGA
mantığında (PL) mı daha hızlı karar verir? Uzman politikalar DAgger ile üç öğrenci ailesine damıtılmış ve hepsi
Digilent Arty Z7-10 kartı üzerinde ölçülmüştür:

- difflogic mantık kapısı ağları (termometre kodlamalı girişle),
- doğrusal politikalar,
- çok katmanlı algılayıcılar (float, 8 bit ve 4 bit nicemlenmiş; FPGA'da hls4ml ve elle yazılmış Verilog çekirdekleri).

Görevler: CartPole, Acrobot, LunarLander, araba-sarkaç swing-up ve Pendubot (RealAIGym çift sarkaç parametreleri).

## Temel bulgular

1. **Karar süresini hesap değil iletişim belirler.** İlk üç görevde FPGA kararının %90'ından fazlası ARM'daki ön işlem
   ve AXI-Lite veri yoludur; PL'deki hesap 30–130 ns sürer.
2. **İki parametreli bir maliyet modeli kart ölçümlerini öngörür:**
   T_yol ≈ 212·W + max(199, t_PL) ns (W: 32 bitlik giriş kelimesi sayısı, t_PL: PL hesap süresi).
3. **İlk üç görev doğrusal bir politikayla çözülür.** Bu görevlerde ARM'ın en hızlı yeterli politikası FPGA'nınkinden
   2,6–5,8 kat hızlıdır.
4. **FPGA büyük ağlarda ve aynı ağın karşılaştırmasında kazanır:** 2x1024 kapı ağlarında 4,5–6,4 kat, Pendubot'ta aynı
   8 bitlik MLP'nin NEON sürümüne karşı 1,46–1,73 kat.
5. **Nicemleme farkı kapatır.** ARM'daki float politika Pendubot'ta FPGA ile başa baş, dayanıklılık hedefinde 1,69 kat
   hızlıdır.
6. **Gözlem PL'de oluştuğunda sonuç tersine döner.** Fizik, kodlama ve politika tek bir IP'de çalıştığında bir CartPole
   adımı 372 ns sürer.
7. **DAgger'ın katkısı yeni durumlardan gelir.** Aynı güncelleme sayısıyla düz taklit (BC) 5 tohumun hiçbirinde,
   DAgger 5 tohumun hepsinde ölçütü sağlar.

Her kart ölçümünden ve büyük eğitim koşusundan önce beklenen sonuçlar `docs/*_tahmin.md` dosyalarına yazılmış, sonuçlar
`docs/*_sonuc.md` dosyalarında "tuttu / tutmadı" olarak işaretlenmiştir.

## Klasör yapısı

| Klasör | İçerik |
|---|---|
| `train/` | Uzman eğitimi (`train_experts.py`), eşik seçimi (`collect_thresholds.py`), kapı ağı damıtma (`pilot.py`), doğrusal ve MLP öğrenciler (`klasik.py`), swing-up ve Pendubot ortamları, tarama betikleri (`*.sh`) |
| `gen/` | Python referansı (`ref.py`), C / VHDL / Verilog / NEON üreteçleri (`gen_*.py`), bit düzeyinde denetimler (`check_*.py`); üretilen başlıklar `gen/out/` altında |
| `contract/` | Arayüz sözleşmesi (termometre, bit sırası, kapı tablosu, AXI kayıt haritası) ve altın test vektörleri |
| `data/` | Eğitilmiş ağlar (`nets/`, `klasik/`), termometre eşikleri, Pendubot parametreleri, gürbüz Pendubot uzmanları |
| `hw/` | Vivado 2024.1 Tcl betikleri, güvenlik kontrolü (`guvenlik_kontrol.tcl`), IP kaynakları (`ip/`) ve testbench'ler (`tb/`) |
| `sw/` | Kart programları (bare-metal ARM, Vitis 2024.1): zamanlama, doğruluk, HIL ve demo uygulamaları |
| `results/` | Ham ölçümler: kart seri çıktıları, CSV'ler, eğitim günlükleri |
| `docs/` | Tahmin ve sonuç belgeleri, sürümler (`surumler.md`), difflogic yaması |
| `analysis/` | Tablo ve şekil betikleri; çıktılar `figs/` altında |
| `demo/` | Kart kayıtlarından oynatılan Pendubot karşılaştırması ve proje sayfası (tarayıcıda açılır) |
| `notebooks/` | İlk haftanın eğitim not defteri |

## Kurulum

Eğitim tarafı (Linux, NVIDIA GPU; sürümler `docs/surumler.md` dosyasında):

```bash
conda create -n fpga-rl python=3.11 -y
conda activate fpga-rl
pip install -r requirements.txt

# difflogic kaynaktan, yeni PyTorch için yamalı kurulur
git clone https://github.com/Felix-Petersen/difflogic
cd difflogic
git apply ../rl-fpga-kapi-aglari/docs/difflogic-torch2.patch
pip install .
cd ..
```

Şekil betikleri ayrıca `matplotlib` ister (`pip install matplotlib`). hls4ml dönüşümü ayrı bir ortamda yapılır; kurulum
komutu `gen/hls4ml_cevir.py` dosyasının başındadır.

Donanım tarafı: Vivado ve Vitis 2024.1, Digilent Arty Z7-10 (xc7z010clg400-1). VHDL benzetimi için GHDL.

## Kullanım

Komutlar depo kökünden çalıştırılır.

```bash
# 1. Uzman, eşikler ve kapı ağı öğrencisi
python train/train_experts.py CartPole-v1
python train/collect_thresholds.py CartPole-v1
python train/pilot.py CartPole-v1 --width 32 --tau 3

# 2. Doğrusal ve MLP öğrenciler (4 bit doğrusal örneği)
python train/klasik.py CartPole-v1 --hidden "" --bits 4

# 3. Ağdan C ve VHDL üret, altın vektörlerle bit düzeyinde denetle
python gen/check_c.py
python gen/check_vhdl.py          # GHDL gerekir

# 4. Tablolar ve şekiller (yalnızca kart ölçümlerinden)
python analysis/karsilastirma.py
python analysis/karar_dokumu.py
```

Kart koşuları için her adımın Vivado betiği `hw/` altındadır. Betik çalıştırıldıktan sonra `hw/guvenlik_kontrol.tcl`
"GECTI" vermeden bitstream üretilmez. Kart programı Vitis'te boş bir uygulamaya `sw/` ve `gen/out/` altındaki ilgili
dosyalar eklenerek `-O2` ile derlenir. Her programın beklediği dosyalar ve platform adı, ilgili `docs/*_tahmin.md`
belgesinde ve programın ilk satırlarında yazılıdır.

Uzman modellerinin çoğu boyut nedeniyle depoda değildir (`.gitignore`); `train/train_experts.py` ile yeniden eğitilir.
Öğrenci ağlarının hepsi `data/` altındadır, bu yüzden üreteçler, denetimler ve kart programları uzman olmadan çalışır.

## Not

Bu depo çalışmanın son hâlidir. Belgelerde geçen kısa commit kimlikleri (ör. `5113a18`) geliştirme sırasında
kullanılan çalışma deposuna aittir.
