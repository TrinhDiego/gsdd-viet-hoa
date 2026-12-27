#!/usr/bin/env python3
"""Quét repo, hoặc một thư mục phát hành, để không lọt ROM, save, BIOS, khoá bí mật hay thông tin cá nhân.

  python3 tools/scan.py          quét mọi file đang được git theo dõi
  python3 tools/scan.py dist     quét thư mục, mở cả file .zip bên trong
"""
import io, re, subprocess, sys, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BAD_EXT = {".nds", ".srl", ".dsi", ".sav", ".dsv", ".gba", ".7z", ".rar", ".pem", ".key", ".pfx", ".env"}
BAD_NAME = re.compile(r"(bios[79]|firmware|biosnds|dsi_nand).*\.bin$|\.ml\d$", re.I)
SECRETS = {
    "token GitHub": rb"gh[pousr]_[A-Za-z0-9]{30,}|github_pat_[A-Za-z0-9_]{40,}",
    "khoá API": rb"AKIA[0-9A-Z]{16}|AIza[0-9A-Za-z_\-]{35}|sk-[A-Za-z0-9_\-]{32,}|xox[baprs]-[A-Za-z0-9-]{20,}",
    "khoá riêng": rb"-----BEGIN [A-Z ]*PRIVATE KEY-----",
    "mật khẩu": rb"(?i)(password|passwd|mat_khau)\s*[:=]\s*['\"][^'\"]{4,}",
    "đường dẫn máy cá nhân": rb"(?i)[A-Z]:\\\\?Users\\\\?[A-Za-z0-9._-]+|/home/[a-z][a-z0-9_-]+/|/Users/[A-Za-z0-9._-]+/|/mnt/user-data",
    "email": rb"[A-Za-z0-9._%+-]+@(gmail|yahoo|outlook|hotmail|icloud)\.[a-z.]{2,}",
}
VENDOR = ("third_party/", "melonDS/melonDS.exe")  # file nguyên gốc của bên thứ ba: chỉ kiểm loại file


def nds_header(d):
    """Nhận ra ROM NDS dù đã đổi đuôi: logo trong header có CRC cố định 0xCF56."""
    return len(d) > 0x200 and d[0x15C:0x15E] == b"\x56\xCF"


def check(name, data):
    p, out = Path(name), []
    if p.suffix.lower() in BAD_EXT or BAD_NAME.search(p.name):
        out.append("loại file bị cấm")
    if nds_header(data):
        out.append("có header của ROM NDS")
    if data[:8] == b"TLMCDDSG":
        out.append("là save của game")
    if not any(v in name for v in VENDOR) and p.name != "scan.py":
        for what, rx in SECRETS.items():
            m = re.search(rx, data)
            if m:
                out.append("%s: %s" % (what, m[0][:40].decode("utf-8", "replace")))
    return out


def walk(name, data):
    yield name, data
    if data[:4] == b"PK\x03\x04":
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            for i in z.infolist():
                if not i.is_dir():
                    yield from walk(name + "!" + i.filename, z.read(i))


def main():
    if len(sys.argv) > 1:
        base = Path(sys.argv[1])
        files = [f for f in base.rglob("*") if f.is_file()]
    else:
        names = subprocess.run(["git", "ls-files", "-z"], cwd=ROOT, capture_output=True, check=True).stdout.decode().split("\0")
        files = [ROOT / n for n in names if n]
    n, bad = 0, []
    for f in files:
        rel = f.relative_to(ROOT).as_posix() if f.is_relative_to(ROOT) else f.as_posix()
        for name, data in walk(rel, f.read_bytes()):
            n += 1
            bad += ["%s: %s" % (name, e) for e in check(name, data)]
    print("\n".join(bad))
    if bad:
        sys.exit("Phát hiện %d vấn đề." % len(bad))
    print("Đã quét %d file, không thấy ROM, save, BIOS, khoá bí mật hay thông tin cá nhân." % n)


if __name__ == "__main__":
    main()
