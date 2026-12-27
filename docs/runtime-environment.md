# Môi trường khởi chạy PBL2

## Quy ước

- Giữ `Makefile`, `src/main_gui.cpp`, `data/`, `assets/` và `build/` trong cấu trúc dự án.
- File chạy chuẩn: `build/QuanLySanBong_GUI.exe` (Windows) hoặc `build/QuanLySanBong_GUI` (Linux).
- Ứng dụng xác định gốc dự án từ vị trí thực của executable, sau đó đặt working directory về gốc trước khi gọi bất cứ Facade/Repository nào. Không dùng `build/data/` làm nguồn thay thế.
- Nếu thiếu `data/` hoặc một trong các file bắt buộc (accounts, fields, bookings, customers, prices, recorded_bookings, reviews, tournaments, teams, matches, venue_seeded), ứng dụng dừng trước khi nạp/seed dữ liệu. File rỗng hợp lệ vẫn được phép theo nghiệp vụ hiện tại. Không thay đổi quy tắc seed/migrate của một bộ dữ liệu hợp lệ.
- Font hệ thống, font đính kèm, rồi font mặc định; icon không có sẽ dùng icon cửa sổ mặc định; giao diện sân vẫn có hình minh họa vẽ sẵn, không khẳng định có ảnh thật. Font mặc định có thể thiếu dấu tiếng Việt.
- File `application.log` nằm ở gốc dự án (dự phòng: cùng thư mục EXE hoặc thư mục tạm). Các ngoại lệ C++ được bắt, lỗi khởi tạo, lỗi nạp dữ liệu và ToastLoi được ghi log. Trên Windows, lỗi nghiêm trọng trước hoặc ngoài khung vẽ ImGui hiện hộp thoại hệ điều hành. Linux không có hộp thoại hệ điều hành tại bước preflight; đọc terminal và log. Lỗi hệ điều hành/crash do assertion không bảo đảm bắt được.
- Thao tác lưu nghiệp vụ thông thường vẫn thực hiện qua Service/Repository. Không xóa, sửa hoặc thay thế dữ liệu trong quá trình điều chỉnh đường dẫn khởi động.

## Kiểm tra trên Windows

Đóng mọi cửa sổ ứng dụng trước khi biên dịch hoặc sao lưu. Chạy CMD:

```cmd
cd /d E:\pbl2-moi
mingw32-make gui
mingw32-make test-runtime
build\QuanLySanBong_GUI.exe --check-runtime
cd build
QuanLySanBong_GUI.exe --check-runtime
cd /d E:\
E:\pbl2-moi\build\QuanLySanBong_GUI.exe --check-runtime
```

Cả ba lệnh kiểm tra phải in cùng ROOT và DATA. Tham số --check-runtime chỉ xác minh thư mục/file, không mở GUI hoặc gọi Facade. Sau đó mở từ thư mục gốc, mở trực tiếp EXE và từ VS Code; dùng cùng tài khoản, cùng dữ liệu để đối chiếu.

## Kiểm tra và sao lưu bộ dữ liệu cũ

Nếu còn `build/data/`, ứng dụng thông báo nhưng không dùng dữ liệu đó. Đóng ứng dụng và chạy:

```cmd
cd /d E:\pbl2-moi
build\QuanLySanBong_GUI.exe --audit-data
```

Lệnh tạo thư mục riêng `build/data-backups/snapshot-.../` gồm `official-data/`, `legacy-data/` và `comparison.txt`. Mỗi file sao lưu được đối chiếu từng byte với nguồn. Không đọc hoặc ghi nội dung bản ghi vào báo cáo.

Trạng thái báo cáo:

- IDENTICAL: nội dung file giống nhau.
- DIFFERENT: hai bản có nội dung khác nhau.
- ONLY_OFFICIAL: chỉ nằm trong data/.
- ONLY_LEGACY: chỉ nằm trong build/data/.

Nếu có DIFFERENT hoặc ONLY_LEGACY, phải xem xét nghiệp vụ và đối chiếu bản ghi trước khi bỏ thư mục cũ. Không copy chồng toàn bộ hai bộ dữ liệu lên nhau; quan hệ sân, tài khoản, đặt sân và giải đấu có thể bị sai. Không mở ứng dụng khác trong lúc sao lưu. Không tự động xóa hoặc hợp nhất dữ liệu. Sau khi xác nhận, có thể đổi tên thư mục build/data thành build/data-retired để giữ khả năng khôi phục. Bản sao lưu dưới build bị bỏ qua bởi Git, nhưng nên lưu thêm ngoài thư mục build nếu sau này cần xóa build.

## Kiểm thử

`mingw32-make test-runtime` hoặc `make test-runtime` chạy fixture tạm, không cần OpenGL và không dùng dữ liệu thật. Các trường hợp: CWD gốc/build/thư mục bên ngoài, đường dẫn Unicode, thiếu thư mục/file, EXE đặt sai chỗ, tài nguyên không bắt buộc, log, sao lưu và đối chiếu byte, bỏ qua thư mục dữ liệu cũ.

Sau khi chạy thành công, vẫn cần kiểm thử trực quan trên Windows (nhấp đúp và Makefile).
