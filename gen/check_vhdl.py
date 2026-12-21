"""Tum aglar icin VHDL uret ve GHDL ile altin vektorlere karsi simule et (AXI uzerinden).
Kullanim (repo kokunden): python gen/check_vhdl.py [data/nets/*.json]   (ghdl gerekir)"""
import glob, os, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ref, gen_vhdl


def main():
    nets = sys.argv[1:] or sorted(glob.glob("data/nets/*.json"))
    root = os.getcwd()
    fails = 0
    for path in nets:
        net = ref.load_net(path)
        gold = f"{root}/contract/golden_{ref.NAMES[net['task']]}_{net['net_id']}.txt"
        if not os.path.exists(gold):
            subprocess.run([sys.executable, "gen/golden.py", path], check=True)
        subprocess.run([sys.executable, "gen/gen_vhdl.py", path], check=True, capture_output=True)
        tag = gen_vhdl.tag_of(net)
        work = tempfile.mkdtemp()
        cmds = [["ghdl", "-a", "--std=08", "-Wno-hide", f"{root}/hw/ip/gatenet/axi_gn_{tag}.vhd", f"{root}/hw/tb/tb_gn_{tag}.vhd"],
                ["ghdl", "-e", "--std=08", f"tb_gn_{tag}"],
                ["ghdl", "-r", "--std=08", f"tb_gn_{tag}", f"-gGOLDEN={gold}"]]
        out = ""
        for c in cmds:
            r = subprocess.run(c, cwd=work, capture_output=True, text=True)
            out += r.stdout + r.stderr
            if r.returncode:
                break
        line = [l for l in out.splitlines() if "vektor" in l]
        ok = r.returncode == 0 and "TB: GECTI" in out
        print(f"{tag}: {line[-1].split('note): ')[-1] if line else out[-400:]} -> {'GECTI' if ok else 'KALDI'}")
        fails += not ok
    print("SONUC:", "GECTI" if fails == 0 else f"{fails} HATA")
    sys.exit(fails != 0)


if __name__ == "__main__":
    main()
