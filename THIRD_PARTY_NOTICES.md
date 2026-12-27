# Thành phần của bên thứ ba

## Golden Sun: Dark Dawn

Trò chơi, tên gọi và nhân vật thuộc về Nintendo và Camelot Software Planning. Đây là bản dịch của người hâm mộ, không liên quan và không được các công ty này bảo trợ.

Repo và bộ phát hành không chứa ROM, BIOS, firmware hay save. File `.xdelta` chỉ dùng được khi người chơi đã có bản game của mình. Vài ảnh chụp trong game trên trang web dùng để minh hoạ bản dịch.

## Phần mềm đi kèm bộ Windows

| Thành phần | Phiên bản | Giấy phép | Ghi chú |
|---|---|---|---|
| [melonDS](https://melonds.kuribo64.net) | 1.1 | GNU GPL v3 trở lên | File chạy chính thức, không sửa đổi. Bản quyền thuộc melonDS team. Toàn văn giấy phép: `melonDS/LICENSE.txt` trong bộ cài. |
| [XZ Embedded](https://github.com/tukaani-project/xz-embedded) | commit `52f2742ffcc8e19ad8fed94c03b8b16337b28bd0` | 0BSD | Biên dịch vào launcher để giải nén patch. |
| [zlib](https://zlib.net) | 1.3.2 | zlib | Biên dịch vào launcher để đọc ROM trong file .zip. |

**Mã nguồn melonDS.** Bộ cài dùng nguyên file `melonDS.exe` trong [bản phát hành 1.1](https://github.com/melonDS-emu/melonDS/releases/tag/1.1). Mã nguồn tương ứng: <https://github.com/melonDS-emu/melonDS/tree/1.1>. Nếu đường dẫn này không còn, hãy mở Issue, dự án sẽ cung cấp bản sao mã nguồn.

melonDS là chương trình độc lập, launcher chỉ khởi động nó. File chạy melonDS có sẵn các thư viện Qt 6, SDL2, libarchive, zstd và một số thư viện khác, theo giấy phép ghi trong mã nguồn của melonDS.

## Font trên trang web

| Font | Giấy phép |
|---|---|
| [Alegreya](https://github.com/huertatipografica/Alegreya) | SIL Open Font License 1.1 |
| [Be Vietnam Pro](https://github.com/bettergui/BeVietnamPro) | SIL Open Font License 1.1 |

Toàn văn: [`docs/fonts/OFL-Alegreya.txt`](docs/fonts/OFL-Alegreya.txt) và [`docs/fonts/OFL-BeVietnamPro.txt`](docs/fonts/OFL-BeVietnamPro.txt).
