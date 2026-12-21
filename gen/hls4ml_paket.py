"""hls4ml projelerini (gen/hls4ml_cevir.py ciktisi) laptopta Vitis HLS + Vivado OOC sentezi icin tek zip'e koyar.
- Klasor adlari kisa (Windows 260 karakter siniri): cp_lin4, ac_16x16, ll_64x64 ...
- Linux .so dosyalari, hls4ml'in ap_types kopyasi (Vitis HLS kendi basliklarini kullanir) ve __pycache__ alinmaz.
- build_opt.tcl: yalnizca C sentezi (csim / cosim / dogrulama kapali: bit denetimi bulutta yapildi).
- Siralama MAC sayisina gore (kucukten buyuge); en buyugu (ll_64x64) en sonda, uzun surerse durdurulabilir.
- Yanina hw/hls_ooc.tcl ve uretilen hls_hepsi.bat konur (bat'in bir kopyasi hw/ altina da yazilir).
Kullanim: python gen/hls4ml_paket.py [--src gen/out/hls4ml] [--zip hls4ml.zip]"""
import argparse, json, os, re, shutil, sys, tempfile, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hls4ml_cevir as hc

OPT = """array set opt {
    reset      1
    csim       0
    synth      1
    cosim      0
    validation 0
    export     0
    vsynth     0
    fifo_opt   0
}
"""
HLS = r"C:\Xilinx\Vitis_HLS\2024.1\bin\vitis_hls.bat"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", default="gen/out/hls4ml")
    ap.add_argument("--zip", default="hls4ml.zip")
    ap.add_argument("--ag", nargs="*", default=hc.VARSAYILAN)
    ap.add_argument("--proje", default="klasik", help="gen/hls4ml_cevir.py'deki --proje ile ayni")
    ap.add_argument("--kok", default="h4", help="zip icindeki ust klasor (laptopta C:\\fpga\\<kok>)")
    ap.add_argument("--cesit", nargs="*", default=[None], help="gen/hls4ml_cevir.py'deki --cesit ile ayni ('' = varsayilan)")
    ap.add_argument("--sira", nargs="*", default=None, help="kisa adlarin sentez sirasi (varsayilan: MAC'a gore)")
    a = ap.parse_args()
    satir = []
    cs = [c or None for c in a.cesit]
    for n, c in [(n, c) for n in a.ag for c in cs]:
        d = json.load(open(f"data/klasik/{n}.json"))
        satir.append((sum(L["n_in"] * L["n_out"] for L in d["layers"]), hc.kisa_ad(n, c), n, c))
    satir.sort(key=lambda r: (r[0], r[1]))
    if a.sira:
        satir.sort(key=lambda r: a.sira.index(r[1]))
    tmp = tempfile.mkdtemp()
    kok = os.path.join(tmp, a.kok)
    os.makedirs(kok)
    ign = shutil.ignore_patterns("*.so", "ap_types", "__pycache__", "*.o", "klasik_prj")
    for _, k, n, c in satir:
        src = os.path.join(a.src, n + ("_" + c if c else ""))
        assert os.path.isfile(os.path.join(src, "build_prj.tcl")), f"yok: {src} (once gen/hls4ml_cevir.py)"
        shutil.copytree(src, os.path.join(kok, k), ignore=ign)
        open(os.path.join(kok, k, "build_opt.tcl"), "w").write(OPT)
    open(os.path.join(kok, "sira.txt"), "w").write("".join(f"{k} {n} {m} {hc.proje_adi(n, a.proje, c)}\n" for m, k, n, c in satir))
    bat = ["@echo off",
           "rem Otomatik uretildi: gen/hls4ml_paket.py. Her ag icin Vitis HLS C sentezi (csim/cosim yok).",
           f"rem Kullanim: C:\\fpga\\{a.kok} icinde  .\\hls_hepsi.bat   Gunluk: <ag>\\hls.log",
           f'set HLS={HLS}',
           'if not exist "%HLS%" (echo HATA: %HLS% yok & exit /b 1)']
    for i, (m, k, n, c) in enumerate(satir, 1):
        bat += [f"echo [%time%] {i}/{len(satir)} {k} ({m} MAC) basladi",
                f"pushd {k}",
                'call "%HLS%" -f build_prj.tcl > hls.log 2>&1',
                "popd",
                f'if exist {k}\\{hc.proje_adi(n, a.proje, c)}_prj\\solution1\\syn\\report\\csynth.xml (echo [%time%] {k} TAMAM) '
                f'else (echo [%time%] {k} HATA: {k}\\hls.log)']
    bat.append("echo HLS BITTI")
    txt = "\r\n".join(bat) + "\r\n"
    open(os.path.join(kok, "hls_hepsi.bat"), "w", newline="").write(txt)
    if a.proje == "klasik" and cs == [None]:
        open("hw/hls_hepsi.bat", "w", newline="").write(txt)
    shutil.copy("hw/hls_ooc.tcl", kok)
    tek = ["@echo off",
           "rem Otomatik uretildi: gen/hls4ml_paket.py. Tek komut: Vitis HLS (hls_hepsi.bat), sonra Vivado OOC (hls_ooc.tcl).",
           f"rem Kullanim: C:\\fpga\\{a.kok} icinde  .\\sentez_hepsi.bat   Sonuc: hls_kaynak.csv",
           "cd /d %~dp0",
           "call hls_hepsi.bat",
           # Vivado ciktisi ekrana akar (dosyaya yonlendirilince pencere bos gorunuyor, durdu saniliyordu); ayni metin hls_ooc.log'da.
           "echo [%time%] Vivado OOC basladi: ag basina yaklasik 5 dakika. Pencerede Ctrl+C'ye basmayin (durdurur).",
           r"call C:\Xilinx\Vivado\2024.1\bin\vivado.bat -mode batch -nojournal -log hls_ooc.log -source hls_ooc.tcl",
           "echo.",
           'findstr /C:"HLS OOC" hls_ooc.log',
           "echo.",
           "echo ==== hls_kaynak.csv ====",
           "type hls_kaynak.csv",
           "echo HEPSI BITTI"]
    open(os.path.join(kok, "sentez_hepsi.bat"), "w", newline="").write("\r\n".join(tek) + "\r\n")
    with zipfile.ZipFile(a.zip, "w", zipfile.ZIP_DEFLATED) as z:
        for r, _, fs in os.walk(kok):
            for f in fs:
                p = os.path.join(r, f)
                z.write(p, os.path.relpath(p, tmp))
    nf = sum(len(fs) for _, _, fs in os.walk(kok))
    print(f"{a.zip}: {len(satir)} proje, {nf} dosya, {os.path.getsize(a.zip) / 1e6:.1f} MB")
    for m, k, n, c in satir:
        print(f"  {k:14s} {m:5d} MAC  {n} {c or ''}")
    shutil.rmtree(tmp)


if __name__ == "__main__":
    main()
