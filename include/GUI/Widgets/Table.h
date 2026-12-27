#pragma once

#include <functional>
#include <string>
#include <vector>
#include <imgui.h>

namespace Widgets {

// Cấu hình một cột trong bảng
struct TableColumn {
    std::string tenCot;
    float chieuRong = 0.0f; // 0: tự động co giãn theo tỷ lệ
    ImGuiTableColumnFlags flags = 0;
    float align = 0.5f; // Căn giữa mặc định
    bool wrap = false; // Cho phép nhiều dòng với tên, ghi chú và nội dung dài
};

// Dữ liệu của một dòng trong bảng
struct TableRow {
    std::string id;
    std::vector<std::string> oDuLieu;
    void* duLieuTuyChon = nullptr;
    std::vector<std::string> khoaSapXep; // Giá trị gốc để sắp xếp, nếu có
};

// Trạng thái tìm kiếm, sắp xếp và phân trang của bảng
struct TableState {
    std::string tuKhoaTimKiem;
    int soDongMoiTrang = 10;
    int trangHienTai = 1;
    int cotSapXep = 0;
    bool sapXepTangDan = true;
    std::string idDangChon; // ID ổn định khi lọc hoặc nạp lại
};

// LÝ DO CHỌN: Bảng dữ liệu chuyên nghiệp bọc ImGuiTable kết hợp tìm kiếm tức thời,
// sắp xếp theo từng cột, tô xen kẽ dòng, phân trang linh hoạt và callback khi click dòng.
std::string TuKhoaThuong(const std::string& value);
void TextCell(const char* text, float align = 0.5f, bool wrap = false);

// Bảng dữ liệu khóa cột, phân bổ độ rộng tối thiểu trước rồi chia phần dư.
// Hàm tự vẽ header căn giữa, giữ sắp xếp nếu được bật. EndTable khi trả true.
bool BeginDataTable(const char* id, const std::vector<TableColumn>& cols,
                    ImGuiTableFlags flags, float scrollHeight, bool scrollY = false,
                    std::vector<float>* cellWidths = nullptr);
bool Table(
    const char* id,
    const std::vector<TableColumn>& cacCot,
    const std::vector<TableRow>& danhSachDong,
    TableState& state,
    const std::function<void(const TableRow&, int cot)>& customRenderCell = nullptr,
    const std::function<void(const TableRow&)>& onDongClicked = nullptr,
    ImGuiTableFlags extraFlags = ImGuiTableFlags_None
);

}  // namespace Widgets
