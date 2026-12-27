#!/usr/bin/env python3
"""Sinh dữ liệu giả, build và chạy bộ kiểm thử lõi launcher.

  python3 tests/run_tests.py build   sinh dữ liệu và build vào build/test (cần mingw-w64 và xdelta3)
  python3 tests/run_tests.py run     chạy trên Windows, hoặc qua Wine trên Linux
Không dùng và không cần ROM thật.
"""
import copy, os, random, shutil, subprocess, sys, zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import build as B
import hashlib

OUT = B.ROOT / "build/test"
FX = OUT / "data"


def make():
    shutil.rmtree(OUT, ignore_errors=True)
    FX.mkdir(parents=True)
    rnd = random.Random(1)
    size = 10 * 1024 * 1024  # hơn 8 MB để patch có nhiều đoạn, giống bản thật
    rom = bytearray(rnd.randbytes(size // 2) + bytes(size // 2))
    rom[0:16] = b"GOLDENSUN_DDBO5E"
    vh = bytearray(rom)
    for _ in range(400):
        p = rnd.randrange(64, size - 200)
        vh[p:p + 40] = ("Câu dịch số %d. " % p).encode()[:40].ljust(40)
    newer = bytearray(vh)
    newer[5000:5010] = b"BAN MOI HON"[:10]
    eu = bytearray(rom)
    eu[12:16] = b"BO5P"
    dump = bytearray(rom)
    dump[3000000:3000010] = b"CHEP LOI!!"
    w = lambda n, d: (FX / n).write_bytes(bytes(d))
    w("goc.nds", rom), w("viethoa.nds", vh), w("moi.nds", newer), w("chauau.nds", eu), w("chep-loi.nds", dump), w("rac.nds", rnd.randbytes(300000))
    enc = lambda o, a, *x: subprocess.run(["xdelta3", "-e", "-f", *x, "-s", str(FX / "goc.nds"), str(FX / a), str(FX / o)], check=True)
    enc("ok.xdelta", "viethoa.nds", "-S", "lzma", "-9"), enc("khong-nen.xdelta", "viethoa.nds", "-S", "none"), enc("moi.xdelta", "moi.nds", "-S", "lzma")
    ok = (FX / "ok.xdelta").read_bytes()
    bad = bytearray(ok)
    bad[len(bad) // 2] ^= 0x55
    for f in sorted((B.ROOT / "tests/data").glob("*.xdelta")):  # patch từng làm văng bộ giải mã
        shutil.copy(f, FX)
    w("hong.xdelta", bad), w("cut.xdelta", ok[:len(ok) * 2 // 3])
    for name, kind in (("goc.zip", zipfile.ZIP_DEFLATED), ("goc-store.zip", zipfile.ZIP_STORED)):
        with zipfile.ZipFile(FX / name, "w", kind) as z:
            z.writestr("doc.txt", "x")
            z.writestr("Golden Sun - Dark Dawn (USA) (En,Es).nds", bytes(rom))
    g = bytearray((FX / "goc.zip").read_bytes())
    w("goc-cut.zip", g[:len(g) // 2])
    g[len(g) // 3] ^= 0xFF
    w("goc-hong.zip", g)
    with zipfile.ZipFile(FX / "khong-rom.zip", "w") as z:
        z.writestr("tailieu.txt", "x" * 100)
    sav = bytearray(b"\xff" * 262144)
    for i in range(0, 262144, 0x4000):
        sav[i:i + 8] = b"TLMCDDSG"
    sav[0x20:0x24], sav[0x100] = b"DDSG", 77
    w("desmume.dsv", bytes(sav) + b"|<--Snip above here to create a raw sav by excluding this DeSmuME savedata footer:" + bytes(24) + b"|-DESMUME SAVE-|")
    h = lambda n, a=hashlib.sha256: a((FX / n).read_bytes()).hexdigest()
    v = copy.deepcopy(B.info())
    v["base"].update(size=size, sha1=h("goc.nds", hashlib.sha1), sha256=h("goc.nds"))
    v["output_size"] = size
    v["patches"] = [{"version": "1.0.8", "patch_sha256": h("ok.xdelta"), "output_sha256": h("viethoa.nds")},
                    {"version": "1.0.7", "patch_sha256": h("khong-nen.xdelta"), "output_sha256": h("viethoa.nds")}]
    B.generate(OUT / "gen", v, zip_min=100000)
    B.compile_exe(OUT / "test_launcher.exe", [B.ROOT / "tests/test_launcher.c"], OUT / "gen", ["-Wno-unused-function"])


def run():
    exe = [str(OUT / "test_launcher.exe"), str(FX)]
    env = dict(os.environ)
    if os.name != "nt":
        exe = [os.environ.get("WINE", "wine"), *exe]
        env.setdefault("WINEDEBUG", "-all")
    sys.exit(subprocess.run(exe, env=env).returncode)


if __name__ == "__main__":
    {"build": make, "run": run}.get(sys.argv[1] if len(sys.argv) > 1 else "", lambda: sys.exit(__doc__))()
