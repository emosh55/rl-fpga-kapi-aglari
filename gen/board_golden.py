"""Kart programi (sw/policy_timing.c) icin altin vektorlerin bir alt kumesini C basligina yazar.
Her 5. satir alinir (gercek durum, rastgele gozlem ve rastgele kelime kisimlarinin hepsinden).
Kullanim: python gen/board_golden.py  ->  gen/out/board/golden_board.h"""
import os

NETS = [("cp", "contract/golden_cartpole_G-2x128_k16_tau8_s0.txt", 2, 2),
        ("ac", "contract/golden_acrobot_G-2x128_k16_tau8_s0.txt", 3, 3)]


def main():
    os.makedirs("gen/out/board", exist_ok=True)
    out = ["/* Otomatik uretildi: gen/board_golden.py. Elle degistirmeyin. */",
           "#ifndef GOLDEN_BOARD_H", "#define GOLDEN_BOARD_H", "#include <stdint.h>"]
    for p, path, W, A in NETS:
        rows = [l.split("|") for l in open(path) if not l.startswith("#")][::5]
        out.append(f"/* {path}: {len(rows)} satir */")
        out.append(f"#define {p.upper()}_GOLD_N {len(rows)}")
        out.append(f"static const uint32_t {p}_gold_in[{len(rows)}][{W}] = {{")
        out += ["    {" + ", ".join("0x" + w for w in r[0].split()) + "}," for r in rows]
        out.append("};")
        out.append(f"static const int16_t {p}_gold_s[{len(rows)}][{A}] = {{")
        out += ["    {" + ", ".join(r[1].split()) + "}," for r in rows]
        out.append("};")
        out.append(f"static const uint8_t {p}_gold_a[{len(rows)}] = {{" + ", ".join(r[2].strip() for r in rows) + "};")
    out.append("#endif")
    open("gen/out/board/golden_board.h", "w").write("\n".join(out) + "\n")
    print("gen/out/board/golden_board.h yazildi")


if __name__ == "__main__":
    main()
