#!/usr/bin/env python3
"""Build launcher và đóng gói bản phát hành.

  python3 tools/build.py exe    build launcher vào build/
  python3 tools/build.py pack   build rồi đóng gói vào dist/
  python3 tools/build.py sync   ghi số phiên bản từ version.json vào README và trang web
  python3 tools/build.py check  kiểm tra mọi nơi đã khớp version.json (dùng trong CI)

Mọi số phiên bản và mã băm chỉ khai báo ở version.json. Cần Python 3.9+ và mingw-w64.
"""
import hashlib, json, os, re, shutil, subprocess, sys, urllib.request, zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BUILD, DIST = ROOT / "build", ROOT / "dist"
CC = os.environ.get("CC", "x86_64-w64-mingw32-gcc")
RC = os.environ.get("RC", "x86_64-w64-mingw32-windres")
FOLDER = "Golden Sun Dark Dawn VH"
EXE = FOLDER + ".exe"
XZ, ZL = ROOT / "third_party/xz-embedded", ROOT / "third_party/zlib"
LIBS = "-lcomctl32 -lshell32 -lole32 -luuid -lgdiplus -lmsimg32 -lgdi32 -lcomdlg32 -lbcrypt".split()
CFLAGS = ["-std=gnu11", "-O2", "-Wall", "-Wextra", "-Wno-missing-field-initializers", "-Wno-misleading-indentation",
          "-Wno-cast-function-type", "-Wno-format-truncation", "-finput-charset=UTF-8", "-static",
          "-fstack-protector-strong", "-ffile-prefix-map=%s=." % ROOT,
          "-DXZ_DEC_SINGLE", "-DXZ_DEC_DYNALLOC", "-DXZ_USE_CRC64", "-DXZ_DEC_ANY_CHECK"]
LDFLAGS = ["-Wl,--dynamicbase,--nxcompat,--high-entropy-va", "-Wl,--no-insert-timestamp"]
STAMP = (2026, 1, 1, 0, 0, 0)  # ngày cố định trong zip để build lại ra đúng file cũ


def info():
    return json.loads((ROOT / "version.json").read_text("utf-8"))


def sha256(data):
    return hashlib.sha256(data if isinstance(data, bytes) else Path(data).read_bytes()).hexdigest()


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, "utf-8", newline="\n")


def release_header(v, zip_min=1 << 20):
    b = v["base"]
    rows = "".join('  { L"_v%s", "%s", "%s" },\n' % (p["version"], p["patch_sha256"], p["output_sha256"]) for p in v["patches"])
    return f'''// Sinh tự động từ version.json. Đừng sửa tay.
#pragma once
#define LAUNCHER_VERSION L"{v["launcher"]}"
#define TRANSLATOR L"{v["translator"]}"
#define BASE_SIZE {b["size"]}ll
#define BASE_CODE "{b["code"]}"
#define BASE_SHA1 "{b["sha1"]}"
#define BASE_SHA256 "{b["sha256"]}" // để trống khi chưa có mã đối chiếu
#define OUT_SIZE {v["output_size"]}ll
#define ZIP_MIN {zip_min}u
typedef struct {{ const wchar_t *tag; const char *patch, *out; }} release;
static const release RELEASES[] = {{
{rows}}};
#define NRELEASES ((int)(sizeof RELEASES / sizeof RELEASES[0]))
'''


def generate(gen, v, **kw):
    write(gen / "release.h", release_header(v, **kw))
    toml = (ROOT / "config/melonDS.toml").read_text("utf-8")
    write(gen / "config_default.h", "// Sinh tự động từ config/melonDS.toml. Đừng sửa tay.\n#pragma once\nstatic const char CONFIG[] =\n"
          + "".join("  %s\n" % json.dumps(l + "\n") for l in toml.splitlines()) + ";\n")
    n = [int(x) for x in v["launcher"].split(".")] + [0]
    write(gen / "version_rc.h", '#define VER_NUM %d,%d,%d,%d\n#define VER_STR "%s"\n' % (*n[:4], v["launcher"]))


def lib_sources():
    return [str(XZ / f) for f in ("xz_crc32.c", "xz_crc64.c", "xz_dec_stream.c", "xz_dec_lzma2.c")] + \
           [str(ZL / f) for f in ("adler32.c", "crc32.c", "inffast.c", "inflate.c", "inftrees.c", "zutil.c")]


def compile_exe(out, sources, gen, extra=()):
    objs = []
    for s in lib_sources():
        o = gen / (Path(s).stem + ".o")
        subprocess.run([CC, "-O2", "-w", "-c", s, "-o", str(o), f"-I{XZ}", f"-I{ZL}", "-ffile-prefix-map=%s=." % ROOT, "-DXZ_DEC_SINGLE", "-DXZ_DEC_DYNALLOC", "-DXZ_USE_CRC64", "-DXZ_DEC_ANY_CHECK"], check=True)
        objs.append(str(o))
    subprocess.run([CC, *CFLAGS, f"-I{gen}", f"-I{ROOT/'launcher/src'}", f"-I{XZ}", f"-I{ZL}", *extra, *map(str, sources), *objs, *LDFLAGS, "-o", str(out), *LIBS], check=True)


def build_exe():
    v, gen = info(), BUILD / "gen"
    generate(gen, v)
    subprocess.run([RC, "-I", str(gen), "-I", str(ROOT / "launcher/res"), str(ROOT / "launcher/res/app.rc"), "-O", "coff", "-o", str(gen / "app.o")], check=True)
    compile_exe(BUILD / EXE, [ROOT / "launcher/src/main.c", gen / "app.o"], gen, ["-Werror", "-mwindows", "-s"])
    print("build/%s  %s" % (EXE, sha256(BUILD / EXE)))


def fetch_melonds(v):
    m, f = v["melonds"], BUILD / "melonDS.zip"
    if not f.exists() or sha256(f) != m["sha256"]:
        f.parent.mkdir(exist_ok=True)
        with urllib.request.urlopen(m["url"]) as r, open(f, "wb") as o:
            shutil.copyfileobj(r, o)
    if sha256(f) != m["sha256"]:
        sys.exit("melonDS tải về sai SHA-256, dừng lại.")
    with zipfile.ZipFile(f) as z:
        return z.read("melonDS.exe")


def guide(v):
    t = (ROOT / "config/HUONG DAN.txt").read_text("utf-8")
    t = t.replace("{{version}}", v["version"]).replace("{{translator}}", v["translator"]).replace("{{repo}}", v["repo"])
    return ("\ufeff" + t.replace("\r\n", "\n").replace("\n", "\r\n")).encode("utf-8")


def check_patch(path):
    """Launcher chỉ nhận đoạn nguồn tối đa 64 MB, Rom Patcher JS không đọc patch có nén thêm.
    Tạo patch bằng: xdelta3 -e -9 -S none -A -s goc.nds viethoa.nds ten.xdelta (không dùng -B)."""
    b, p = path.read_bytes(), 5

    def vint():
        nonlocal p
        v = 0
        while True:
            c = b[p]
            p += 1
            v = v << 7 | c & 127
            if c < 128:
                return v

    if b[:4] != b"\xd6\xc3\xc4\x00" or b[4] & 3:
        sys.exit("%s: không phải patch xdelta dạng không nén thêm." % path.name)
    if b[4] & 4:
        p += vint()
    while p < len(b):
        kind = b[p]
        p += 1
        if kind & 1:
            size = vint()
            vint()
            if size > 64 << 20:
                sys.exit("%s: đoạn nguồn %d MB, vượt mức 64 MB của launcher." % (path.name, size >> 20))
        n = vint()
        p += n


def pack():
    for f in (ROOT / "patch").glob("*.xdelta"):
        check_patch(f)
    v = info()
    p = v["patches"][0]
    patch = (ROOT / "patch" / p["file"]).read_bytes()
    if sha256(patch) != p["patch_sha256"]:
        sys.exit("File patch không khớp SHA-256 trong version.json.")
    build_exe()
    crlf = lambda f: (ROOT / f).read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
    files = {
        EXE: (BUILD / EXE).read_bytes(),
        p["file"]: patch,
        "HUONG DAN.txt": guide(v),
        "melonDS/melonDS.exe": fetch_melonds(v),
        "melonDS/LICENSE.txt": crlf("third_party/melonDS/LICENSE"),
        "melonDS/portable/melonDS.toml": (ROOT / "config/melonDS.toml").read_bytes(),
        "Giay phep/LICENSE.txt": crlf("LICENSE"),
        "Giay phep/THIRD_PARTY_NOTICES.txt": crlf("THIRD_PARTY_NOTICES.md"),
        "Giay phep/xz-embedded.txt": crlf("third_party/xz-embedded/COPYING"),
        "Giay phep/zlib.txt": crlf("third_party/zlib/LICENSE"),
    }
    DIST.mkdir(exist_ok=True)
    for f in DIST.iterdir():
        f.unlink()
    with zipfile.ZipFile(DIST / "GSDD_VietHoa_PC.zip", "w") as z:
        for name in sorted(files):
            i = zipfile.ZipInfo(FOLDER + "/" + name, STAMP)
            i.compress_type, i.external_attr, i.create_system = zipfile.ZIP_DEFLATED, 0o644 << 16, 0
            z.writestr(i, files[name], compresslevel=9)
    (DIST / p["file"]).write_bytes(patch)
    write(DIST / "RELEASE_NOTES.md", release_notes(v))
    names = ["GSDD_VietHoa_PC.zip", p["file"]]
    write(DIST / "SHA256SUMS.txt", "".join("%s  %s\n" % (sha256(DIST / n), n) for n in names))
    print((DIST / "SHA256SUMS.txt").read_text())


def changelog_section(version):
    t = (ROOT / "CHANGELOG.md").read_text("utf-8")
    m = re.search(r"^## %s\b[^\n]*\n(.*?)(?=^## |\Z)" % re.escape(version), t, re.S | re.M)
    if not m:
        sys.exit("CHANGELOG.md chưa có mục %s." % version)
    return m[1].strip()


def release_notes(v):
    p = v["patches"][0]
    return f"""Người dịch: {v["translator"]}

**Tải file nào?**

- `GSDD_VietHoa_PC.zip`: chơi trên Windows 10/11 64-bit, có launcher và giả lập đã chỉnh sẵn.
- `{p["file"]}`: chơi trên Mac, Android, iPhone, hoặc cho người quen tự patch.

Không kèm file game. Cần bản {v["base"]["name"]}, chưa patch.

{changelog_section(v["version"])}

Mã SHA-256 của hai file trên nằm trong `SHA256SUMS.txt`. Mã của `{EXE}` bên trong bộ Windows, để đối chiếu khi tự build:

`{sha256(BUILD / EXE)}`
"""


def synced(v):
    """Các đoạn sinh tự động, đặt giữa hai dấu <!-- tên --> và <!-- /tên -->."""
    p, repo = v["patches"][0], v["repo"]
    y, m, d = v["date"].split("-")
    dl = f"https://github.com/{repo}/releases/download/v{v['version']}"
    return {
        "version": v["version"], "date": f"{int(d)}/{int(m)}/{y}", "translator": v["translator"],
        "patch-sha": p["patch_sha256"], "output-sha": p["output_sha256"], "base-sha1": v["base"]["sha1"], "base-crc": v["base"]["crc32"].upper(),
    }, {"pc": f"{dl}/GSDD_VietHoa_PC.zip", "patch": f"{dl}/{p['file']}", "sums": f"{dl}/SHA256SUMS.txt"}


def sync(check=False):
    v = info()
    texts, links = synced(v)
    bad = []
    for f in ("README.md", "docs/index.html"):
        path = ROOT / f
        old = new = path.read_text("utf-8")
        for k, val in texts.items():
            new = re.sub(r"(<!-- %s -->).*?(<!-- /%s -->)" % (k, k), lambda m: m[1] + val + m[2], new, flags=re.S)
        for k, url in links.items():
            new = re.sub(r'(href=")[^"]*(" data-dl="%s")' % k, lambda m: m[1] + url + m[2], new)
            new = re.sub(r"(\[[^\]]*\]\()[^)]*(\)<!-- dl:%s -->)" % k, lambda m: m[1] + url + m[2], new)
        new = re.sub(r'("softwareVersion": ")[^"]*', lambda m: m[1] + v["version"], new)
        if new != old:
            bad.append(f)
            if not check:
                write(path, new)
    if not check:
        print("Đã cập nhật: " + (", ".join(bad) or "không có gì thay đổi"))
        return
    errs = ["%s chưa khớp version.json, hãy chạy: python3 tools/build.py sync" % f for f in bad]
    p = v["patches"][0]
    if p["version"] != v["version"] or p["file"] != "GSDD_VietHoa_v%s.xdelta" % v["version"]:
        errs.append("patches[0] trong version.json không phải bản %s" % v["version"])
    elif sha256(ROOT / "patch" / p["file"]) != p["patch_sha256"]:
        errs.append("patch/%s sai SHA-256" % p["file"])
    if [x.name for x in (ROOT / "patch").iterdir()] != [p["file"]]:
        errs.append("Thư mục patch/ chỉ được chứa bản hiện tại")
    changelog_section(v["version"])
    if "{{" in guide(v).decode("utf-8-sig"):
        errs.append("HUONG DAN.txt còn ô chưa điền")
    if errs:
        sys.exit("\n".join(errs))
    print("version.json khớp mọi nơi: v%s, launcher %s" % (v["version"], v["launcher"]))


if __name__ == "__main__":
    cmds = {"exe": build_exe, "pack": pack, "sync": sync, "check": lambda: sync(True)}
    if len(sys.argv) != 2 or sys.argv[1] not in cmds:
        sys.exit(__doc__)
    cmds[sys.argv[1]]()
