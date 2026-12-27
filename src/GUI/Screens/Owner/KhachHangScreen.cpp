#include "GUI/Screens/Owner/KhachHangScreen.h"

#include <algorithm>

#include <imgui.h>
#include "GUI/Widgets/FacilityPicker.h"

#include "GUI/Theme/Theme.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/Layout.h"

namespace GUI::Screens::Owner {

void KhachHangScreen::onEnter() {
    // Cấu hình bảng danh bạ khách hàng
    tableColsDanhBa_ = {
        {u8"STT", 60.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Họ và tên", 180.0f, ImGuiTableColumnFlags_WidthStretch},
        {u8"Số điện thoại", 130.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Số lần đặt", 110.0f, ImGuiTableColumnFlags_WidthFixed, 1.0f},
        {u8"Số lần hủy", 110.0f, ImGuiTableColumnFlags_WidthFixed, 1.0f}
    };

    reloadViewModel();
}

void KhachHangScreen::onExit() {
}

void KhachHangScreen::reloadViewModel() {
    auto& facade = GUI::App::Facade::getInstance();

    // 1. Nạp danh bạ khách hàng
    facilities_ = facade.getCoSoCuaChuSan();
    danhSachKhach_ = facade.getDanhSachKhachHangCuaChuSan(facilityFilter_);
    tableRowsDanhBa_.clear();

    for (size_t i = 0; i < danhSachKhach_.size(); ++i) {
        const auto& kh = danhSachKhach_[i];
        Widgets::TableRow row;
        row.id = kh.sdt; // Dùng SĐT làm định danh duy nhất

        row.oDuLieu = {
            std::to_string(i + 1),
            kh.hoTen,
            kh.sdt,
            std::to_string(kh.soLanDat),
            std::to_string(kh.soLanHuy)
        };
        tableRowsDanhBa_.push_back(row);
    }

    // 2. Nạp chi tiết khách hàng đang chọn (nếu có)
    // LÝ DO CHỌN: Nạp chi tiết từ danh sách đã lọc theo chủ sân, không tra cứu dữ liệu toàn cục.
    if (!sdtDangChon_.empty()) {
        auto khach = std::find_if(
            danhSachKhach_.begin(),
            danhSachKhach_.end(),
            [this](const GUI::App::KhachHangInfo& item) {
                return item.sdt == sdtDangChon_;
            }
        );
        if (khach != danhSachKhach_.end()) {
            khachDangChon_ = *khach;
            lichSuDatCuaKhach_ =
                facade.getLichSuDatCuaKhachCuaChuSan(sdtDangChon_, facilityFilter_);
            danhGiaCuaKhach_ =
                facade.getDanhGiaCuaKhachCuaChuSan(sdtDangChon_, facilityFilter_);
        } else {
            sdtDangChon_.clear();
        }
    }

    // 3. Nạp danh sách đánh giá nhận xét
    // LÝ DO CHỌN: LinkedList quản lý danh sách đánh giá nhận xét,
    // các đánh giá mới nhất được chèn vào đầu danh sách với độ phức tạp O(1).
    danhSachSan_ = facade.getDanhSachSanBongCuaChuSan(true);
    danhSachDanhGia_ = facade.getDanhSachDanhGia();
    if (!facilityFilter_.empty()) {
        danhSachSan_.erase(std::remove_if(danhSachSan_.begin(), danhSachSan_.end(),
            [&](const auto& f){ return f.facilityId != facilityFilter_; }), danhSachSan_.end());
        danhSachDanhGia_.erase(std::remove_if(danhSachDanhGia_.begin(), danhSachDanhGia_.end(), [&](const auto& r){
            return std::none_of(danhSachSan_.begin(), danhSachSan_.end(), [&](const auto& f){ return f.maSan == r.maSan; });
        }), danhSachDanhGia_.end());
    }
    locSanIndex_ = 0;
    diemTBToanCoSo_ = 0.0f;
    for (const auto& r : danhSachDanhGia_) diemTBToanCoSo_ += r.soSao;
    if (!danhSachDanhGia_.empty()) diemTBToanCoSo_ /= static_cast<float>(danhSachDanhGia_.size());
    diemTBTungSan_ = facade.getDiemTrungBinhTungSan();
}

void KhachHangScreen::render() {
    if (Widgets::FacilityPicker("##customer_facility", facilities_, facilityFilter_, true)) reloadViewModel();
    // LÝ DO CHỌN: Tab Bar chuẩn Modern SaaS hiển thị TextPrimary tương phản cao trên nền Surface
    if (ImGui::BeginTabBar("##KhachHangTabBar", ImGuiTabBarFlags_None)) {
        if (ImGui::BeginTabItem(u8"Danh bạ khách hàng")) {
            renderTabDanhBa();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem(u8"Đánh giá & Nhận xét")) {
            renderTabDanhGia();
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

}

void KhachHangScreen::renderTabDanhBa() {
    const auto renderDanhBa = [this]() {
        Widgets::Card("card_cust_contact_list", u8"Danh bạ khách hàng cơ sở sân", [this]() {
            ImGui::TextWrapped(u8"Tìm theo SĐT hoặc tên khách. Bấm một dòng để xem hồ sơ và lịch sử đặt sân.");
            Widgets::Table("tbl_cust_contacts", tableColsDanhBa_, tableRowsDanhBa_,
                tableStateDanhBa_, nullptr, [this](const Widgets::TableRow& row) {
                    sdtDangChon_ = row.id;
                    reloadViewModel();
                });
            if (tableStateDanhBa_.idDangChon.empty()) sdtDangChon_.clear();
        });
    };
    if (sdtDangChon_.empty()) {
        renderDanhBa();
    } else {
        Widgets::HaiCot("customer_split", 540, 360, 400, renderDanhBa,
            [this]() { if (!sdtDangChon_.empty()) renderPanelChiTietKhachHang(); });
    }
    tableStateDanhBa_.idDangChon = sdtDangChon_;
}

}  // namespace GUI::Screens::Owner
