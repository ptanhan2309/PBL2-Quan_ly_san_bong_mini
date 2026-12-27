#pragma once

#include <map>
#include <string>
#include <vector>
#include "GUI/App/Facade.h"
#include "GUI/App/Screen.h"
#include "GUI/Widgets/Table.h"

namespace GUI::Screens::Owner {

// LÝ DO CHỌN: KhachHangScreen tập trung vào danh bạ, thống kê booking và đánh giá khách hàng.
class KhachHangScreen : public GUI::App::Screen {
public:
    KhachHangScreen() = default;
    ~KhachHangScreen() override = default;

    void onEnter() override;
    void render() override;
    void onExit() override;

    // Nạp lại toàn bộ dữ liệu ViewModel từ Facade sau khi có thao tác thay đổi
    void reloadViewModel();

private:
    std::vector<VenueFacilityRecord> facilities_;
    std::string facilityFilter_;
    void renderTabDanhBa();
    void renderTabDanhGia();

    void renderPanelChiTietKhachHang();

    // ==========================================
    // DỮ LIỆU VIEWMODEL (Nạp ở onEnter & sau thao tác)
    // ==========================================
    // Tab 1: Danh bạ & Panel chi tiết
    std::vector<GUI::App::KhachHangInfo> danhSachKhach_;
    std::vector<Widgets::TableColumn> tableColsDanhBa_;
    std::vector<Widgets::TableRow> tableRowsDanhBa_;
    Widgets::TableState tableStateDanhBa_;

    // Khách hàng đang được chọn xem chi tiết
    std::string sdtDangChon_;
    GUI::App::KhachHangInfo khachDangChon_;
    std::vector<GUI::App::DonDatSanInfo> lichSuDatCuaKhach_;
    std::vector<GUI::App::DanhGiaInfo> danhGiaCuaKhach_;

    // Đánh giá & Điểm trung bình sân
    std::vector<GUI::App::SanBongInfo> danhSachSan_;
    std::vector<GUI::App::DanhGiaInfo> danhSachDanhGia_;
    int locSanIndex_ = 0;
    int locSoSao_ = 0; // 0: Tất cả, 1..5 sao
    float diemTBToanCoSo_ = 5.0f;
    std::map<std::string, float> diemTBTungSan_;
};

}  // namespace GUI::Screens::Owner
