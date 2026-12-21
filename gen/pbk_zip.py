"""Pendubot FPGA cekirdegi laptop paketleri (Vivado + Vitis), iki cesit:
  pb_64_v   (8 bit 64, bozulmasiz ag): hw/pbv_vivado.zip  -> C:/fpga/pbv,  proje C:/fpga/pbk,  platform arty_pbk
  pb_6432_v (8 bit 64x32, gurbuz ag):  hw/pbv2_vivado.zip -> C:/fpga/pbv2, proje C:/fpga/pbk2, platform arty_pbk2
Vitis: sw/pbk_vitis.zip ve sw/pbk2_vitis.zip (duz; Empty Application'in src klasorune).
Once: gen/gen_mlp_v(2).py (cekirdek), gen/gen_pb_kart.py (kart paketi), gen/gen_pbk.py (kabuk, testbench, tablo).
Kullanim: python gen/pbk_zip.py [--hedef paketler]"""
import argparse, glob, os, zipfile

CESIT = {
    "pb_64_v": dict(klasor="pbv", proje=None, kart="gen/out/pb", tablo="gen/out/pbk", vivado="pbv_vivado.zip",
                    vitis="pbk_vitis.zip"),
    "pb_6432_v": dict(klasor="pbv2", proje="pbk2", kart="gen/out/pbg", tablo="gen/out/pbk_pb_6432_v",
                      vivado="pbv2_vivado.zip", vitis="pbk2_vitis.zip"),
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--hedef", default="paketler")
    a = ap.parse_args()
    os.makedirs(f"{a.hedef}/hw", exist_ok=True); os.makedirs(f"{a.hedef}/sw", exist_ok=True)
    for tag, c in CESIT.items():
        k = c["klasor"]
        yol = f"{a.hedef}/hw/{c['vivado']}"
        dosya = [f"hw/ip/pbk/axi_pbk_{tag}.v", f"hw/ip/pbv/hk_{tag}.v", f"hw/tb/tb_pbk_{tag}.v", "hw/pbk.tcl",
                 "hw/pbkb_bitstream.tcl", "hw/guvenlik_kontrol.tcl"]
        with zipfile.ZipFile(yol, "w", zipfile.ZIP_DEFLATED) as z:
            for f in dosya:
                z.write(f, f"{k}/{os.path.basename(f)}")
            z.writestr(f"{k}/pbk_etiket.txt", tag + "\n")
            if c["proje"]:
                z.writestr(f"{k}/pbk_proje.txt", c["proje"] + "\n")
            n = len(z.namelist())
        print(f"{yol}: {n} dosya ({k}/)")
        yol = f"{a.hedef}/sw/{c['vitis']}"
        dosya = ["sw/pbk_test.c", "sw/pb_fizik.h", f"{c['kart']}/pb_data.h", f"{c['tablo']}/pbk_table.h"]
        dosya += sorted(glob.glob(f"{c['kart']}/klasik/*")) + sorted(glob.glob(f"{c['kart']}/neon/*"))
        assert len(set(map(os.path.basename, dosya))) == len(dosya), "ayni adli iki dosya"
        with zipfile.ZipFile(yol, "w", zipfile.ZIP_DEFLATED) as z:
            for f in dosya:
                z.write(f, os.path.basename(f))
        print(f"{yol}: {len(dosya)} dosya (duz)")


if __name__ == "__main__":
    main()
