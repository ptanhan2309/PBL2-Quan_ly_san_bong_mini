#include "GUI/Screens/Owner/FieldManagementScreen.h"

#include <algorithm>
#include <cstdio>
#include <imgui.h>

#include "Core/DateTime.h"
#include "GUI/App/ViewFormat.h"
#include "GUI/Theme/Theme.h"
#include "GUI/App/Session.h"
#include "GUI/Widgets/Badge.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/ComboRadio.h"
#include "GUI/Widgets/InputFields.h"
#include "GUI/Widgets/Modal.h"
#include "GUI/Widgets/TimePicker.h"
#include "GUI/Widgets/Toast.h"
#include "GUI/Widgets/FacilityPicker.h"

namespace GUI::Screens::Owner {

FieldManagementScreen::FieldManagementScreen(std::function<void()> onChuyenSangWizard)
    : onChuyenSangWizardCallback_(std::move(onChuyenSangWizard)) {}

void FieldManagementScreen::onEnter() {
    const std::string today = DateTime::today();
    ngayXemSlot_ = today.substr(8, 2) + "/" + today.substr(5, 2) + "/" +
                   today.substr(0, 4);
    // Thiết lập cấu hình cột cho Bảng danh sách sân
    tableColsSan_ = {
        {u8"Mã sân", 90.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Tên sân bóng", 200.0f, ImGuiTableColumnFlags_WidthStretch, 0.5f, true},
        {u8"Loại sân", 100.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Giá thuê (VNĐ/h)", 130.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Trạng thái", 120.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Hành động", 305.0f, ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort}
    };

    reloadViewModel();
}

void FieldManagementScreen::onExit() {
}

void FieldManagementScreen::reloadViewModel() {
    auto& facade = GUI::App::Facade::getInstance();
    loiGiaThue_.clear();
    facilities_ = facade.getCoSoCuaChuSan();
    coSoChon_ = facade.getCoSoDangChon();
    coSoActive_ = false;
    for (const auto& f : facilities_) if (f.facilityKey() == coSoChon_) {
        gioMoCua_ = f.openTime; gioDongCua_ = f.closeTime; coSoActive_ = f.active;
        cho60_ = f.allows60Minutes; cho90_ = f.allows90Minutes;
        if ((viewDuration_ == 60 && !cho60_) || (viewDuration_ == 90 && !cho90_))
            viewDuration_ = cho90_ ? 90 : 60;
        break;
    }

    // 1. Nạp danh sách sân
    danhSachSan_ = facade.getDanhSachSanBongCuaChuSan();
    tableRowsSan_.clear();
    dsMaSanSlot_.clear();

    for (const auto& san : danhSachSan_) {
        Widgets::TableRow row;
        row.id = san.maSan;
        row.oDuLieu = {
            san.maSan,
            san.tenSan,
            u8"Sân " + std::to_string(san.loaiSan) + u8" người",
            GUI::App::ViewFormat::nhomNghin(san.giaThueGio),
            !san.coSoHoatDong || san.fieldStatus==1 ? u8"Ngừng hoạt động" : san.fieldStatus==2 ? u8"Bảo trì" : u8"Sẵn sàng",
            "" // Cột hành động
        };
        tableRowsSan_.push_back(row);
        dsMaSanSlot_.push_back(san.maSan);
    }

    // 2. Nạp danh sách khung giờ
    danhSachKhungGio_ = facade.getDanhSachKhungGio(viewDuration_);
    dsKhungGioSlot_.clear();
    for (const auto& kg : danhSachKhungGio_) {
        dsKhungGioSlot_.push_back(kg.batDau + " - " + kg.ketThuc);
    }

    // 3. Nạp tình trạng Slot theo ngày
    maTranSlot_ = facade.getTinhTrangSlotTheoNgay(ngayXemSlot_, viewDuration_);
}

void FieldManagementScreen::render() {
    auto desired=coSoChon_;
    if(Widgets::FacilityPicker("##owner_facility",facilities_,desired) && desired!=coSoChon_) {
        requestLeave([this,desired](){
            if(GUI::App::Facade::getInstance().chonCoSo(desired)){
                maSanDangSua_.clear();maSanCanXoa_.clear();maSanUploadAnh_.clear();bookingToComplete_.clear();
                reloadViewModel();
            }
        });
    }
    if (Widgets::NutChinh(u8"+ Khởi tạo cụm sân mới", ImVec2(220, 34)) && onChuyenSangWizardCallback_)
        { onChuyenSangWizardCallback_(); }
    if (coSoChon_.empty()) { ImGui::TextUnformatted(u8"Chưa có cơ sở để quản lý."); return; }
    if (ImGui::GetContentRegionAvail().x >= 420.0f) ImGui::SameLine();
    if (Widgets::NutPhu(coSoActive_ ? u8"Ngừng hoạt động" : u8"Mở lại cơ sở", ImVec2(180, 34)))
        Widgets::MoModalXacNhan(u8"Xác nhận trạng thái cơ sở");
    Widgets::ModalXacNhan(u8"Xác nhận trạng thái cơ sở",
        coSoActive_ ? u8"Ngừng nhận lượt đặt mới, giữ nguyên toàn bộ lịch sử?" : u8"Cho phép cơ sở nhận lượt đặt mới?",
        [this]() { auto result = GUI::App::Facade::getInstance().doiTrangThaiCoSo(!coSoActive_);
                   if (result.ok) reloadViewModel(); else Widgets::ToastLoi(result.loi); },
        u8"Xác nhận", u8"Hủy", false);
    if (!coSoActive_) ImGui::TextWrapped(u8"Cơ sở đang ngừng hoạt động; không nhận đặt sân mới.");
    if (cho60_ && cho90_) {
        const bool a = ImGui::RadioButton(u8"Xem ca 60 phút", viewDuration_ == 60);
        ImGui::SameLine();
        const bool b = ImGui::RadioButton(u8"Xem ca 90 phút", viewDuration_ == 90);
        if ((a && viewDuration_!=60)||(b && viewDuration_!=90)) requestLeave([this,a](){viewDuration_=a?60:90;reloadViewModel();});
    }
    ImGui::Spacing();
    // LÝ DO CHỌN: Tab Bar chuẩn Modern SaaS không cần ép màu chữ WhiteCard,
    // sử dụng TextPrimary trên nền Surface trắng và chỉ báo TabSelectedOverline xanh lá thương hiệu.
    if (ImGui::BeginTabBar("##FieldManagementTabBar", ImGuiTabBarFlags_None)) {
        if (ImGui::BeginTabItem(u8"Danh sách sân bóng")) {
            renderTabDanhSachSan();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem(u8"Khung giờ hoạt động")) {
            renderTabKhungGio();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem(u8"Bảng giá thuê")) {
            renderTabGiaThueMaTran();
            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem(u8"Tình trạng theo ngày")) {
            renderTabTinhTrangTheoNgay();
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    // Render các Modal xác nhận thao tác
    renderModalXoaSan();
    renderModalSuaSan();
    renderModalThemNhanh();
    renderModalUploadAnhSan();
    renderPendingNavigation();
}

void FieldManagementScreen::renderTabDanhSachSan() {
    Widgets::Card("card_tab_field_list", u8"Danh sách sân bóng trong cơ sở", [this]() {
        ImGui::BeginDisabled(!coSoActive_);
        if (Widgets::NutChinh(u8"+ Thêm nhanh sân mới", ImVec2(220.0f, 36.0f))) {
            loaiSanThemNhanh_ = 5;
            soLuongSanThemNhanh_ = 1;
            loiThemNhanh_.clear();
            Widgets::MoModalXacNhan(u8"Thêm nhanh sân bóng");
        }
        ImGui::EndDisabled();

        ImGui::Spacing();
        ImGui::Spacing();

        // Render Table danh sách sân bóng
        std::string toggleId; int nextStatus=0;
        Widgets::Table(
            "tbl_field_list",
            tableColsSan_,
            tableRowsSan_,
            tableStateSan_,
            [this, &toggleId,&nextStatus](const Widgets::TableRow& row, int col) {
                if (col == 4) {
                    // Trạng thái: hiển thị Badge
                    bool isBaoTri = (row.oDuLieu[4] == u8"Bảo trì");
                    if(row.oDuLieu[4]==u8"Ngừng hoạt động") Widgets::BadgeCanhBao(u8"Ngừng hoạt động");
                    else if (isBaoTri) {
                        Widgets::BadgeBaoTri(u8"Bảo trì");
                    } else {
                        Widgets::BadgeTrong(u8"Sẵn sàng");
                    }
                } else if (col == 5) {
                    const float scale = Widgets::TyLeBang();
                    const float buttonHeight = ImGui::GetFrameHeight();
                    const float buttonWidth = 52.0f * scale;
                    const float statusButtonWidth = 112.0f * scale;
                    const float gap = 6.0f * scale;
                    Widgets::CanGiuaHang(buttonHeight);
                    Widgets::CanGiuaCot(buttonWidth * 3 + statusButtonWidth + 3 * gap);
                    // Hành động: Sửa, Khóa/Mở, Xóa
                    std::string maSan = row.id;

                    // Nút Sửa
                    std::string btnSuaId = u8"Sửa##" + maSan;
                    if (Widgets::NutPhu(btnSuaId.c_str(), ImVec2(buttonWidth, buttonHeight))) {
                        auto san = GUI::App::Facade::getInstance().getSanBong(maSan);
                        if (san) {
                            maSanDangSua_ = san->maSan;
                            tenSanDangSua_ = san->tenSan;
                            loaiSanDangSua_ = san->loaiSan;
                            Widgets::MoModalXacNhan(u8"Chỉnh sửa thông tin sân bóng");
                        }
                    }

                    ImGui::SameLine(0.0f, gap);

                    if(Widgets::NutPhu(u8"Trạng thái", ImVec2(statusButtonWidth, buttonHeight))) ImGui::OpenPopup("##field_status");
                    if(ImGui::BeginPopup("##field_status")){
                        if(ImGui::Selectable(u8"Sẵn sàng")){toggleId=maSan;nextStatus=0;}
                        if(ImGui::Selectable(u8"Bảo trì")){toggleId=maSan;nextStatus=2;}
                        if(ImGui::Selectable(u8"Ngừng hoạt động")){toggleId=maSan;nextStatus=1;}
                        ImGui::EndPopup();
                    }
                    ImGui::SameLine(0.0f, gap);

                    if (Widgets::NutPhu(u8"Ảnh", ImVec2(buttonWidth, buttonHeight))) {
                        maSanUploadAnh_ = maSan;
                        tenSanUploadAnh_ = row.oDuLieu[1];
                        duongDanAnhMoi_ = GUI::App::Facade::getInstance().getAnhSan(maSan);
                        Widgets::MoModalXacNhan(u8"Cập nhật ảnh sân bóng");
                    }
                    ImGui::SameLine(0.0f, gap);
                    // Nút Xóa (yêu cầu ModalXacNhan)
                    std::string btnXoaId = u8"Xóa##" + maSan;
                    if (Widgets::NutNguyHiem(btnXoaId.c_str(), ImVec2(buttonWidth, buttonHeight))) {
                        maSanCanXoa_ = maSan;
                        Widgets::MoModalXacNhan(u8"Xác nhận xóa sân bóng");
                    }
                } else {
                    Widgets::TextCell(row.oDuLieu[col].c_str(), 0.5f, col == 1);
                }
            }
        );
        if (!toggleId.empty()) {
            const auto kq = GUI::App::Facade::getInstance().setTrangThaiSan(toggleId,nextStatus);
            if (kq.ok) reloadViewModel();
            else if (!kq.loi.empty()) Widgets::ToastLoi(kq.loi);
        }
    });
}

}  // namespace GUI::Screens::Owner
