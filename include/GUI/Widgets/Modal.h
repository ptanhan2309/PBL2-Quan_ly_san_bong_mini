#pragma once

#include <functional>

namespace Widgets {

// LÝ DO CHỌN: Hộp thoại Modal chuẩn giúp chặn tương tác ngoài ý muốn và yêu cầu người dùng
// xác nhận tường minh trước khi thực hiện các hành động quan trọng (như hủy đặt sân, xóa dữ liệu).

// Kích hoạt mở popup modal xác nhận theo tiêu đề
void MoModalXacNhan(const char* tieuDe);

// Kiểm tra và kích hoạt mở popup nếu có yêu cầu mở đang chờ
bool KiemTraVaMoModal(const char* tieuDe);

// Modal chung: luôn giữ bề rộng và tâm theo viewport; gọi EndModal nếu trả true.
bool BeginModal(const char* tieuDe, float width = 480.0f);
void EndModal();

// Render modal xác nhận (gọi mỗi frame tại nơi quản lý màn hình hoặc loop)
bool ModalXacNhan(
    const char* tieuDe,
    const char* noiDung,
    const std::function<void()>& onDongY,
    const char* labelDongY = u8"Đồng ý",
    const char* labelHuy = u8"Hủy bỏ",
    bool laNguyHiem = false
);

}  // namespace Widgets
