# Bảo mật

## Báo lỗ hổng

Dùng nút **Report a vulnerability** trong tab Security của repo để báo riêng. Đừng mở Issue công khai cho lỗi có thể bị lợi dụng. Dự án do một người làm lúc rảnh, thường trả lời trong vòng một tuần.

Nếu bạn không thấy nút đó, hãy mở Issue xin cách liên hệ, đừng ghi chi tiết lỗi.

Phạm vi: launcher, công cụ build và trang web. Lỗi của melonDS xin báo cho [melonDS](https://github.com/melonDS-emu/melonDS/issues).

## Launcher làm gì trên máy bạn

- Chỉ đọc và ghi trong thư mục chứa nó, cộng với file game bạn tự chọn.
- Không kết nối mạng, không gửi dữ liệu, không cần quyền quản trị, không ghi registry.
- Khi game đang chạy: đăng ký phím F1 đến F8 lúc cửa sổ game ở phía trước để chặn bấm nhầm, và tắt tiếng riêng melonDS khi bạn giữ Space.

## Kiểm tra file tải về

Chỉ tải từ trang [Releases](https://github.com/TrinhDiego/gsdd-viet-hoa/releases) của repo này. Mở PowerShell ở thư mục chứa file rồi chạy:

```powershell
Get-FileHash .\GSDD_VietHoa_PC.zip
```

So kết quả với `SHA256SUMS.txt` đính kèm bản phát hành. Nếu không khớp, đừng mở file.

Bạn không cần và không nên tắt phần mềm diệt virus. Nếu nó cảnh báo, hãy gửi file lên [VirusTotal](https://www.virustotal.com) để xem thêm ý kiến, mở Issue cho dự án biết, hoặc dùng file `.xdelta` thay cho bộ Windows.

## Tự build

Mã nguồn launcher, XZ Embedded và zlib nằm trong repo ở phiên bản cố định. melonDS 1.1 được tải từ trang chính thức lúc đóng gói, sai mã SHA-256 thì dừng. Cách build có trong README. GitHub Actions build bộ phát hành từ chính mã nguồn này.
