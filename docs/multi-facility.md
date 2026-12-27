# Quản lý nhiều cụm sân

## Áp dụng
Patch này dựa trên bản PBL2 8de66a6 đã áp dụng hai patch UI toàn diện và runtime environment.
Đóng ứng dụng, sao lưu nguyên thư mục `data/` và đối chiếu `build/data/` trước khi chạy.
Kiểm tra bằng `git apply --check PBL2-fix-multi-facility.patch` rồi mới áp dụng.
Không sử dụng `git reset --hard` hoặc xóa dữ liệu. Không chạy song song bản EXE cũ và mới.
Build lại bằng `make gui` trong terminal có GNU Make/MinGW (Windows). Chạy đúng bản build mới.

## Mô hình và lưu trữ
- Chủ sân giữ nguyên ownerId. Cụm mới có mã CS-* duy nhất. Sân vật lý có facilityId.
- Cụm mặc định dùng chính mã ownerId làm khóa tương thích; không đổi mã sân, mã đơn, mã khách.
- `facilities.txt`: facilityId|ownerId|name|address|phone|open|close|60|90|active.
- `fields.txt`: giữ sáu cột hiện hành, thêm facilityId ở cuối. Đọc được cả định dạng sáu cột cũ và bảy cột legacy có giá.
- `prices.txt`: giữ năm cột cũ, thêm facilityId ở cuối. Bảng giá tra theo khóa cơ sở.
- Lần chạy đầu lấy cấu hình mặc định từ accounts.txt vào facilities.txt. Bản ghi sân/giá cũ chưa có mã cơ sở được ánh xạ khi đọc và ghi khóa mới vào lần lưu tiếp theo.
- Dữ liệu đặt sân, khách, đánh giá, giải đấu giữ định dạng và mã tham chiếu. Facility của lịch sử lấy từ sân đã đặt, không cho chuyển sân giữa các cơ sở.
- Nếu trước đây đã tạo gộp nhiều cơ sở thì tất cả sân cũ vẫn thuộc cơ sở mặc định; không tự suy đoán và không tự chuyển lịch sử.
- Khi tạo cơ sở, lưu bản sao ba file catalog (*.facility-create.bak) và ghi journal facility-create.pending trước khi ghi. Nếu gián đoạn, lần khởi động sau phục hồi và báo lỗi nếu thiếu backup; không tự xóa backup. Không sửa các file bằng tay khi ứng dụng chạy.
- Không xóa cứng cơ sở; ngừng hoạt động chỉ khi không còn lượt đặt chưa hoàn thành hoặc giải đã duyệt trong tương lai. Khi mở lại, sân bảo trì vẫn bảo trì.

## Kiểm thử
`make test-multi-facility`: kiểm thử dữ liệu mẫu sao chép vào build/sandbox; chạy độc lập.
`make test-facade`: kiểm thử API GUI, chọn cơ sở, thêm sân, giá, đặt sân và lọc lịch sử.
`make test`: bộ hồi quy nghiệp vụ. `make test-ui-layout`: kiểm thử giao diện ImGui không cần màn hình.

## Kiểm tra thủ công trên Windows
1. Chủ sân đăng nhập; ghi nhận số sân cơ sở mặc định.
2. Khởi tạo cơ sở A có sân 5 và 7, ca 60/90, khung giờ 08:00–20:00; cơ sở B có sân 11, giá khác và giờ khác.
3. Đổi dropdown trong Sân bóng: danh sách, giờ, giá và trạng thái phải đổi cùng nhau. Thêm nhanh sân A không được xuất hiện ở B.
4. Tổng quan: kiểm tra tổng số sân bằng tổng các cơ sở; chọn từng cơ sở kiểm tra doanh thu/lịch đặt tương ứng.
5. Khách thuê: kiểm tra thẻ cơ sở, đặt sân, gợi ý, lịch sử, yêu cầu giải, đánh giá. Hai cơ sở cùng chủ phải tách biệt.
6. Chủ sân: danh bạ chung và bộ lọc cơ sở, giải đấu theo cụm.
7. Thử ngừng hoạt động khi có lịch đặt chưa hoàn thành (phải từ chối). Sau khi xử lý lịch, ngừng hoạt động và xác nhận khách không còn thấy cơ sở, dữ liệu lịch sử còn nguyên, sau đó mở lại.
8. Đăng xuất/đăng nhập chủ khác và khởi động lại: kiểm tra phạm vi phân quyền và dữ liệu lưu bền.
9. Mở EXE mới bằng nhấp đúp và Makefile, kiểm tra cùng dữ liệu gốc (theo patch runtime).
