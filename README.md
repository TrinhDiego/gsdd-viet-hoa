<img src="assets/logo.png" width="132" align="right" alt="Logo Đạt Capoo: mèo Xiêm giận dỗi, nước mắt chảy dài, giữa khung cảnh game pixel">

# Golden Sun: Dark Dawn Việt hoá

Bản dịch tiếng Việt của Golden Sun: Dark Dawn (Nintendo DS), kèm launcher để chơi ngay trên Windows.

Phiên bản <!-- version -->1.0.9<!-- /version --> · <!-- date -->28/12/2026<!-- /date --> · Người dịch: <!-- translator -->Đạt Capoo<!-- /translator -->

**[Tải bộ chơi cho Windows](https://github.com/TrinhDiego/gsdd-viet-hoa/releases/download/v1.0.9/GSDD_VietHoa_PC.zip)<!-- dl:pc --> · [Tải file dịch .xdelta](https://github.com/TrinhDiego/gsdd-viet-hoa/releases/download/v1.0.9/GSDD_VietHoa_v1.0.9.xdelta)<!-- dl:patch --> · [Trang web](https://trinhdiego.github.io/gsdd-viet-hoa/)**

> Repo và bộ cài **không có file game**. Bạn cần bản USA (En,Es) lấy từ băng game của mình. Xin đừng hỏi hay đăng link ROM ở đây.

![Launcher: nút Chơi ngay, hai kiểu màn hình, cheat, phím điều khiển, save và sao lưu](docs/img/launcher.webp)

## Chơi trên Windows

Cần Windows 10 hoặc 11 bản 64-bit và khoảng 1 GB trống cho lần đầu.

1. Tải `GSDD_VietHoa_PC.zip` rồi giải nén ra Desktop hoặc ổ D. Đừng chạy ngay trong file zip.
2. Mở `Golden Sun Dark Dawn VH.exe`, kéo thả file game của bạn vào (`.nds` hoặc `.zip`).
3. Bấm **Chơi ngay**. Lần đầu mất chưa tới một phút để vá, các lần sau vào thẳng game.

**Đang dùng bộ cũ?** Giải nén bộ mới ra chỗ khác, chép thư mục `Save` và file game gốc từ bộ cũ sang, rồi mở launcher mới. Chỉ chép file `.xdelta` thì game vẫn lên bản mới, nhưng launcher vẫn là bản cũ.

Launcher lo phần còn lại: giả lập đã chỉnh sẵn, bàn phím và tay cầm Xbox đã gán nút, giữ Space để tua nhanh. Cheat có sẵn nhưng tắt hết.

<details>
<summary>Windows hiện cảnh báo "Windows protected your PC"?</summary>

File chạy chưa có chữ ký số nên Windows chưa biết nó là của ai. Hãy kiểm tra trước khi mở:

1. Mở PowerShell trong thư mục chứa file zip, chạy `Get-FileHash .\GSDD_VietHoa_PC.zip`.
2. So với `SHA256SUMS.txt` ở trang [Releases](https://github.com/TrinhDiego/gsdd-viet-hoa/releases).
3. Trùng thì bấm **More info > Run anyway**. Khác thì xoá đi và tải lại.

Không cần tắt phần mềm diệt virus. Nếu chưa yên tâm, dùng file `.xdelta` hoặc tự build launcher.
</details>

## Chơi trên Mac, Android, iPhone

1. Tải file `.xdelta`.
2. Mở [Rom Patcher JS](https://www.marcrobledo.com/RomPatcher.js/) trên trình duyệt, chọn file game gốc, rồi chọn file `.xdelta`.
3. Mở file `.nds` vừa tạo bằng melonDS (Mac, Android) hoặc Delta (iPhone, iPad).

Điện thoại ít RAM có thể bị văng khi vá file 256 MB. Khi đó hãy vá trên máy tính rồi chép sang.

## Save của bạn

- Mỗi lần bạn lưu trong game, launcher giữ thêm một bản. Lỡ hỏng thì vào **Save và sao lưu** để lấy lại.
- Khôi phục, bật cheat hay lên bản dịch mới đều giữ lại save đang có trước. Không giữ được thì launcher báo và để bạn quyết định, không tự ghi đè.
- Đang chơi dở trên DeSmuME? Đặt file `.dsv` cạnh launcher trước lần chơi đầu, launcher sẽ hỏi rồi chuyển giúp.

Có hai điều nên biết về bản lưu nhanh và lúc tắt máy, ghi trong [KNOWN_ISSUES.md](KNOWN_ISSUES.md).

## Về bản dịch

Đã dịch lời thoại, menu, vật phẩm, chiêu thức, Bách khoa và chữ nằm trong hình. Tên nhân vật, Psynergy và Djinn giữ nguyên để tiện tra wiki tiếng Anh.

AI hỗ trợ dịch nháp và phần kỹ thuật. Đạt Capoo chọn văn phong, chốt xưng hô và thuật ngữ, biên tập và duyệt.

Gặp câu sai hoặc khó hiểu, bạn [báo ở đây](https://github.com/TrinhDiego/gsdd-viet-hoa/issues/new/choose) giúp nhé.

## Đối chiếu file

| File | Mã |
|---|---|
| ROM gốc (USA) (En,Es), 256 MB | CRC32 `<!-- base-crc -->508420E7<!-- /base-crc -->`<br>SHA-1 `<!-- base-sha1 -->298541e857fff37c29f45c043e50d3ae7da00015<!-- /base-sha1 -->` |
| File dịch `.xdelta` | SHA-256 `<!-- patch-sha -->3a6315a9dddecb527240f171ef43d830d0c4209ce962c88894ee5fcff62bfaea<!-- /patch-sha -->` |
| Game sau khi vá | SHA-256 `<!-- output-sha -->5f0100aceef3f83c17aae06d571181cd8d3f10c946e4d040d38a34dcbb3b5e1c<!-- /output-sha -->` |

Mã của `GSDD_VietHoa_PC.zip` nằm trong `SHA256SUMS.txt` của từng bản phát hành.

## Tự build

Trên Ubuntu 24.04 hoặc Debian mới:

```bash
sudo apt install gcc-mingw-w64-x86-64 xdelta3 python3
python3 tools/build.py pack        # ra dist/
python3 tests/run_tests.py build   # kiểm thử, dùng dữ liệu giả
python3 tests/run_tests.py run     # cần Windows hoặc Wine
```

`tools/build.py pack` tải melonDS 1.1 từ trang chính thức và chỉ nhận đúng mã SHA-256 đã ghi. XZ Embedded và zlib nằm sẵn trong `third_party/`. Với cùng phiên bản mingw-w64, file `.exe` build ra giống hệt bản phát hành. File `.zip` có thể khác mã vì mỗi máy nén một kiểu, nên hãy so `.exe` bên trong. Mã của nó có trong ghi chú phát hành.

| Thư mục | Nội dung |
|---|---|
| `launcher/` | Mã nguồn launcher, viết bằng C |
| `patch/` | File dịch của bản hiện tại |
| `config/` | Cài đặt melonDS và hướng dẫn đi kèm bộ cài |
| `docs/` | Trang web |
| `tools/`, `tests/` | Build, quét file cấm, kiểm thử |
| `version.json` | Nơi duy nhất khai báo số phiên bản và mã băm |

<details>
<summary>Ra bản mới</summary>

1. Thay file trong `patch/`, sửa `version.json`, viết mục mới trong `CHANGELOG.md`.
2. Chạy `python3 tools/build.py sync` để cập nhật README và trang web.
3. Đẩy lên một nhánh tên `ban-…`, ví dụ `ban-1.0.9`. Chỉ gộp vào `main` sau khi đã Publish, để link trên trang web không trỏ tới file chưa có.
4. Vào **Actions > Build và kiểm thử > Run workflow**, chọn nhánh đó, tích ô tạo bản Release nháp. Tích thêm ô công khai thì bỏ qua bước 5. Đẩy tag `v1.0.9` cũng cho kết quả như vậy.
5. Xem lại bản nháp rồi bấm Publish.
</details>

## Giấy phép

**Bản dịch:** miễn phí, cứ chia sẻ link. Không bán, không xoá tên người dịch, muốn đăng lại file thì hỏi trước. Xem [điều kiện sử dụng](DIEU_KIEN_SU_DUNG.md).

Mã nguồn của dự án dùng [giấy phép MIT](LICENSE). Giấy phép này không áp dụng cho bản dịch, ảnh trong game, logo và thành phần của bên thứ ba, xem [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Đây là bản dịch miễn phí của người hâm mộ, không liên quan đến Nintendo hay Camelot.
