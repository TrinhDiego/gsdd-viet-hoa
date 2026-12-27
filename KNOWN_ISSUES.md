# Vấn đề đã biết

## Liên quan tới save

- **Mở lại bản lưu nhanh (F1 đến F8) sẽ ghi đè save trong game.** Bản lưu nhanh chứa cả save lúc đó, nên mở bản cũ là save trên ổ đĩa quay về theo. Vì vậy launcher bắt bấm hai lần và sao lưu trước khi mở. Nếu lỡ tay, tắt game rồi vào "Save và sao lưu" để lấy lại.
- **Sau khi game báo "Đã lưu", đợi khoảng 5 giây rồi hãy tắt máy hoặc mở bản lưu nhanh.** melonDS ghi save ra ổ đĩa chậm hơn game vài giây. Thoát game bình thường thì không sao, chỉ mất khi máy sập nguồn hoặc bạn tắt ngang bằng Task Manager.
- Bản lưu nhanh không dùng chung được giữa các bản dịch khác nhau. Trước khi lên bản mới, hãy lưu ở menu Nhật Ký trong game.

- Launcher nhận ra save hỏng nhờ dung lượng và dấu hiệu nhận dạng. Save bị hỏng vài byte ở giữa có thể vẫn lọt qua. Vì vậy launcher giữ nhiều bản cũ.
- Nếu đồng hồ máy từng chạy sai, các bản sao lưu ghi ngày trong tương lai được đánh dấu "Đồng hồ máy sai" và giữ riêng. Launcher không tự dọn chúng, bạn xoá tay khi không cần.

## Hiển thị

- Độ phân giải 4x làm khung thoại hai dòng có một vệt ngang. Launcher để sẵn 3x.
- Câu "đầu nhóm diệt Đại Xà mới chỉ là một đứa nhỏ thôi..." bị game tự xuống dòng giữa chữ "Đại" và "Xà". Vẫn đọc đủ câu.

## Windows

- File chạy chưa có chữ ký số nên SmartScreen có thể hiện cảnh báo. Xem cách đối chiếu mã SHA-256 trong README.
- Thư mục chứa launcher không được quá dài (khoảng 160 ký tự). Để ở Desktop hoặc ổ D là ổn.
- Một số phần mềm diệt virus có thể nhận nhầm. Nếu gặp, hãy mở Issue kèm tên phần mềm và tên cảnh báo, hoặc dùng file `.xdelta`.

## Chưa kiểm chứng đủ

- Tắt tiếng khi giữ Space, lưu nhanh và khôi phục save: đã thử trên một máy Windows, chưa có báo cáo từ các máy khác.
- Tay cầm Xbox: gán nút theo mặc định của melonDS, chưa thử trên tay cầm thật.
- Người dịch đã chơi lại hết cốt truyện với bản 1.0.8. Nhiệm vụ phụ và các nhánh thoại hiếm gặp có thể vẫn còn câu sót, thấy thì báo giúp.
- Vá game trên trình duyệt điện thoại, chơi bằng Delta và melonDS Android: chưa thử trên máy thật.
- SHA-256 của ROM gốc chưa có nguồn công bố, nên launcher nhận dạng ROM bằng SHA-1 trong danh mục No-Intro và SHA-256 của game sau khi vá.
