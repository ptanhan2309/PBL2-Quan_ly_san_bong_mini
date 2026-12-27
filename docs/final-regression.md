# Hoàn thiện nghiệp vụ và giao diện PBL2

## Nền áp dụng

Áp dụng sau ba patch `PBL2-fix-ui-toan-dien.patch`, `PBL2-fix-runtime-environment.patch`, `PBL2-fix-multi-facility.patch`. Patch này chỉ chỉnh nguồn, Makefile, tài liệu và kiểm thử, không sửa trực tiếp data thật hay EXE cũ. Kiến trúc C++17, OOP, Repository/Service/Facade, LinkedList, chỉ mục lịch và Dear ImGui được giữ nguyên.

Đóng ứng dụng trước khi sao lưu data/ và assets/ rồi chạy `git apply --check`. Nếu có xung đột do đã chỉnh thủ công, không ép áp dụng; lưu các thay đổi hiện có và xử lý từng hunk.

## Những quyết định nghiệp vụ

| Yêu cầu | Thay đổi |
|---|---|
| 1–5 | Chặn đổi loại sân, bảo trì hoặc ngừng sân khi còn ca đã xác nhận/giải phù hợp thời gian; giữ lịch sử, phân biệt sẵn sàng, bảo trì và ngừng; xóa cứng chỉ khi không có đặt sân, giải hoặc đánh giá. Sổ mã sân giữ cả mã đã cấp. Ngừng cơ sở yêu cầu giải quyết lịch tương lai và yêu cầu giải chờ duyệt. Kiểm tra khung giờ mới theo lưới thời gian và thời lượng. |
| 6–8 | Bảng giá lọc cơ sở, loại sân tồn tại và thời lượng được hỗ trợ, giữ giá dự phòng; sửa theo nhóm khung giờ, lưu một lần có validate; cảnh báo lưu/bỏ/quay lại khi đổi ngữ cảnh. |
| 9–14 | Mục Đơn đặt sân cho chủ sân có lựa chọn cơ sở, ngày, trạng thái; xác nhận tự động khi đặt hợp lệ; Chờ hoàn thành sau giờ kết thúc, chủ sân xác nhận hoàn thành hoặc Không đến; khách hủy trước giờ bắt đầu, chủ sân hủy trước hoàn thành với lý do; kiểm tra lại giá và khả dụng khi tạo đơn. |
| 15–18 | Thống kê khách hàng theo ca hoàn thành, sắp tới, chờ hoàn thành, hủy và không đến; đánh giá một khách/một sân và sửa đánh giá sau khi đã hoàn thành ca; doanh thu là giá trị ca đã hoàn thành (không phải chứng từ thanh toán); khách mới theo ID và lượt đặt hợp lệ đầu tiên, theo cơ sở hoặc toàn chủ sân. |
| 19–21 | Giải đấu có trạng thái chờ/duyệt/đang diễn ra/kết thúc/từ chối/hủy/hết hạn; trạng thái theo thời gian khi đọc dữ liệu; khách có thể rút yêu cầu chưa duyệt và không đổi cơ sở; chủ sân nhập tổng giá thuê khi duyệt, doanh thu tính khi kết thúc. |
| 22–23 | Khóa file do hệ điều hành quản lý cho một phiên GUI trên data/; mật khẩu giữ nguyên định dạng theo phạm vi đồ án, chưa phù hợp môi trường sản xuất. |
| 24–25 | Giữ nhận diện hiện tại, điều chỉnh bảng trạng thái, hồ sơ khách hàng, bố cục nút đóng, nhãn và modal; cửa sổ giới hạn theo vùng làm việc và bật GLFW scale-to-monitor; chọn ảnh PNG/JPEG, sao chép vào assets/field_photos, tải texture hoặc dùng ảnh dự phòng. Windows có hộp thoại chọn tệp; môi trường không phải Windows dùng đường dẫn. |
| 26 | Bổ sung test-final-regression và kiểm tra khóa trong test-runtime; tích hợp vào make test. |

## Dữ liệu và tương thích

- bookings.txt: thêm trường lý do hủy ở cuối (đọc được bản ghi cũ không có trường này); bổ sung NO_SHOW. Chờ hoàn thành là trạng thái dẫn xuất từ thời gian, không tự đánh dấu đã sử dụng sân.
- tournaments.txt: thêm tổng giá thuê ở cuối (đọc được bản ghi cũ); giá của giải lịch sử thiếu dữ liệu không được tự suy đoán.
- field_ids.txt: danh sách mã đã cấp từ dữ liệu còn tồn tại tại thời điểm cập nhật và các lần cấp tiếp theo; giữ file này khi sao lưu/di chuyển. Không thể biết mã đã bị xóa sạch trước khi patch.
- booking-change.pending và *.booking-change.bak: snapshot cho thao tác kết thúc/hủy đơn; giữ nguyên nếu phát hiện phiên bị gián đoạn để ứng dụng tự phục hồi. Không xóa thủ công trong lúc chạy.
- .gui.lock: file khóa; việc file còn tồn tại sau khi thoát không có nghĩa ứng dụng vẫn đang chạy. OS tự giải phóng khóa.
- Dữ liệu vẫn tập trung ở data/ gốc; build/data/ cũ không tự xóa. Ảnh được lưu riêng trong assets/field_photos.
- Không dùng bản EXE cũ để ghi sau khi dữ liệu đã có định dạng mới. Backup toàn bộ data/ trước lần chạy đầu tiên. Nếu cần quay về bản cũ, phục hồi đồng thời toàn bộ dữ liệu tương ứng.

## Chạy kiểm thử

Mở MSYS2/MinGW shell phù hợp với môi trường build đã dùng trước đây:

```sh
cd /e/pbl2-moi
make test-final-regression
make test-runtime
make test-multi-facility
make test-facade
make test-ui-layout
make test
make gui
```

Chạy các mục test tuần tự, không dùng `-j` cho test vì sandbox Makefile được dùng chung. Các kiểm thử nghiệp vụ chạy trên bản sao data.

Kết quả tại môi trường Linux khi tạo patch: 21 chương trình kiểm thử C++ nghiệp vụ/cấu trúc dữ liệu (bao gồm bài mới), 1 test Facade, 1 test UI layout (100 frame, 4 kích thước viewport), 1 test runtime/khóa dữ liệu đều đạt. Các mã nguồn GUI ngoài entry/renderer được biên dịch thành object; entry/renderer được kiểm tra cú pháp với OpenGL loader đi kèm. Chưa có build và chạy EXE Windows thực tế trong môi trường này.

## Các điểm cần nghiệm thu thủ công

- Windows tại DPI 100%, 125%, 150%, 200%, resize cửa sổ, trạng thái bảng và modal, chuyển cơ sở có giá chưa lưu; hỗ trợ DPI mới cần xác nhận thực tế.
- Bấm chọn ảnh thật, file ảnh lỗi, Unicode, đường dẫn dài; chạy EXE từ Explorer và CMD, mở phiên thứ hai.
- Chọn ca, đổi giá, hủy bằng hai vai trò, kết thúc/không đến; làm mới giao diện khi chuyển ngày hoặc vượt mốc giờ. Trạng thái dẫn xuất được tính khi nạp/làm mới, chưa có bộ đếm nền liên tục trên mọi màn hình.
- Lưới lịch theo ngày có thể chỉ hiển thị một mục nếu nhiều khoảng thời gian giao nhau; kiểm tra chính xác từng đơn trong Đơn đặt sân.
- Giá lịch sử chưa được ghi không được tự tạo; thông báo nghiệp vụ phổ biến đã Việt hóa, một số chi tiết lỗi kỹ thuật hệ điều hành/thư viện có thể vẫn là tiếng Anh.
- Không coi kết quả này là kiểm thử end-to-end Windows hoàn chỉnh. Chưa chứng minh hết mọi tổ hợp dữ liệu cũ, DPI hoặc sự cố I/O; cần đối chiếu trên bản dữ liệu sao lưu trước khi dùng dữ liệu thật.

## Bản tương thích V2

Bản V2 được tạo theo 9 file hiện tại do người dùng gửi. Giữ nguyên các câu thông báo tiếng Việt đã chỉnh thủ công, loại bỏ hai tab thừa ở đầu chuỗi thông báo; giữ tất cả thay đổi nghiệp vụ của patch trước. Phần tiêu đề hồ sơ khách hàng dùng hai cột, cột nút X rộng cố định 36 để luôn dành chỗ bên phải, kể cả khi tiêu đề phải xuống dòng. Tất cả các file còn lại giả định giống nền trước khi áp dụng patch V1; không thêm hoặc sửa dữ liệu.
