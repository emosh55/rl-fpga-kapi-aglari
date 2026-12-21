"""Pendubot model parametrelerini RealAIGym double_pendulum paketinden alir ve data/pendubot_param.json'a yazar.
Paket yoksa ../double_pendulum'a klonlar (yalnizca okunur; kurulmaz). Hangi tasarim/model dosyasi?
  leaderboard/pendubot altindaki simulasyon ayarlarinda en cok gecen design_X.Y / model_A.B cifti secilir;
  bulunamazsa durur ve aday dosyalari listeler. Tork siniri: dosyadaki tl1 (pendubot = omuz motoru), yoksa durur.
Ayrica leaderboard ayarlarindaki dt / t_final / torque_limit satirlarini ekrana basar (karsilastirma icin, degistirmez).
Kullanim: python train/pendubot_param.py [--repo YOL] [--dosya model_parameters.yml]"""
import argparse, collections, glob, json, os, re, subprocess, sys

URL = "https://github.com/dfki-ric-underactuated-lab/double_pendulum.git"
ANAHTAR = ["m1", "m2", "l1", "l2", "r1", "r2", "I1", "I2", "b1", "b2", "cf1", "cf2", "g", "Ir", "gr"]


def oku_yml(yol):
    d = {}
    for satir in open(yol):
        m = re.match(r"\s*([A-Za-z0-9_]+)\s*:\s*([-+0-9.eE]+)\s*$", satir)
        if m:
            d[m[1]] = float(m[2])
    return d


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--repo", default=os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "double_pendulum"))
    p.add_argument("--dosya", default="", help="parametre dosyasini elle sec (repo icinde goreli yol)")
    a = p.parse_args()
    repo = os.path.abspath(a.repo)
    if not os.path.isdir(os.path.join(repo, "data")):
        print(f"double_pendulum klonlaniyor: {repo}", flush=True)
        subprocess.run(["git", "clone", "-q", "--depth", "1", URL, repo], check=True)
    sha = subprocess.run(["git", "-C", repo, "rev-parse", "--short", "HEAD"], capture_output=True, text=True).stdout.strip()
    ymls = sorted(glob.glob(os.path.join(repo, "data", "system_identification", "**", "model_parameters.yml"), recursive=True))
    if not ymls:
        ymls = sorted(glob.glob(os.path.join(repo, "**", "model_parameters.yml"), recursive=True))
    print(f"{len(ymls)} parametre dosyasi bulundu (paket {sha})")

    lb = sorted(glob.glob(os.path.join(repo, "leaderboard", "pendubot", "**", "*.py"), recursive=True))
    say = collections.Counter()
    for f in lb:
        t = open(f, errors="ignore").read()
        for d, m in re.findall(r"(design_[A-Z]\.[0-9]+)[\"'/, ]+.*?(model_[0-9]+\.[0-9]+)", t):
            say[(d, m)] += 1
        for satir in t.splitlines():
            if re.search(r"^\s*(dt|t_final|torque_limit|integrator)\s*=", satir):
                print(f"  {os.path.relpath(f, repo)}: {satir.strip()}")
    print("leaderboard/pendubot tasarim/model sayimi:", dict(say.most_common(5)))

    if a.dosya:
        sec = os.path.join(repo, a.dosya)
    else:
        sec = None
        for (d, m), _ in say.most_common():
            aday = [y for y in ymls if f"/{d}/" in y and f"/{m}/" in y]
            if aday:
                sec = aday[0]
                break
        if sec is None:
            print("HATA: leaderboard ayarlarindan dosya secilemedi. Adaylar:")
            for y in ymls:
                print("  ", os.path.relpath(y, repo))
            print("Birini --dosya ile secin.")
            sys.exit(1)
    d = oku_yml(sec)
    eksik = [k for k in ANAHTAR + ["tl1"] if k not in d]
    if eksik:
        print(f"HATA: {sec} icinde eksik anahtar: {eksik}; okunan: {d}")
        sys.exit(1)
    out = {k: d[k] for k in ANAHTAR}
    out["tmax"] = d["tl1"]
    out["kaynak"] = f"double_pendulum {sha}: {os.path.relpath(sec, repo)}"
    yol = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "pendubot_param.json")
    with open(yol, "w") as f:
        json.dump(out, f, indent=1)
    print(json.dumps(out, indent=1))
    print(f"yazildi: data/pendubot_param.json")


if __name__ == "__main__":
    main()
