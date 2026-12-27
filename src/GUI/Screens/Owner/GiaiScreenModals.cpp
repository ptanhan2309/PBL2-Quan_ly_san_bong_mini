#include "GUI/Screens/Owner/GiaiScreen.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>
#include <imgui.h>

#include "Core/DateTime.h"
#include "GUI/Theme/Theme.h"
#include "GUI/Widgets/Badge.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/ComboRadio.h"
#include "GUI/Widgets/DatePicker.h"
#include "GUI/Widgets/FormValidator.h"
#include "GUI/Widgets/InputFields.h"
#include "GUI/Widgets/Modal.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/Toast.h"
#include "GUI/App/ViewFormat.h"
#include "GiaiScreenHelpers.h"

namespace GUI::Screens::Owner {

using namespace GUI::App::ViewFormat;
using namespace detail;

void GiaiScreen::renderModalXacNhanDuyet(){
    if(Widgets::BeginModal(u8"Xác nhận phê duyệt giải đấu",480)){
        ImGui::TextWrapped(u8"Xác nhận giá thuê tổng cộng cho giải %s.",maGiaiCanDuyet_.c_str());
        Widgets::InputInt(u8"Giá thuê (VNĐ)","##approval_price",approvalPrice_,nullptr,100000,500000);
        ImGui::BeginDisabled(approvalPrice_<=0);
        if(Widgets::NutChinh(u8"Phê duyệt")){
            auto result=GUI::App::Facade::getInstance().duyetGiaiDau(maGiaiCanDuyet_,approvalPrice_);
            if(result.ok){reloadViewModel();ImGui::CloseCurrentPopup();}else Widgets::ToastLoi(result.loi);
        }
        ImGui::EndDisabled();Widgets::CungHangNeuVua(100);
        if(Widgets::NutPhu(u8"Đóng"))ImGui::CloseCurrentPopup();
        Widgets::EndModal();
    }
}

void GiaiScreen::renderModalTuChoi() {
    if (Widgets::BeginModal(u8"Nhập lý do từ chối yêu cầu", 480)) {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::DarkText);
        ImGui::TextWrapped(u8"Vui lòng nhập lý do từ chối giải đấu mã %s:", maGiaiCanTuChoi_.c_str());
        ImGui::PopStyleColor();
        ImGui::Spacing();

        char buf[256];
        std::snprintf(buf, sizeof(buf), "%s", lyDoTuChoi_.c_str());
        ImGui::SetNextItemWidth(360.0f);
        if (ImGui::InputText("##input_reject_reason", buf, sizeof(buf))) {
            lyDoTuChoi_ = buf;
        }

        ImGui::Spacing();
        ImGui::Spacing();

        if (Widgets::NutNguyHiem(u8"Xác nhận từ chối", ImVec2(160.0f, 32.0f))) {
            auto kq = GUI::App::Facade::getInstance().tuChoiGiaiDau(maGiaiCanTuChoi_, lyDoTuChoi_);
            if (kq.ok) {
                reloadViewModel();
                ImGui::CloseCurrentPopup();
            } else {
                Widgets::ToastLoi(kq.loi);
            }
        }

        ImGui::SameLine(0.0f, 12.0f);

        if (Widgets::NutPhu(u8"Hủy bỏ", ImVec2(100.0f, 32.0f))) {
            ImGui::CloseCurrentPopup();
        }

        Widgets::EndModal();
    }
}

void GiaiScreen::renderModalSuaGiai() {
    if (moPopupSua_) {
        ImGui::OpenPopup(u8"Chỉnh sửa thông tin giải đấu");
        moPopupSua_ = false;
    }

    if (Widgets::BeginModal(u8"Chỉnh sửa thông tin giải đấu", 560)) {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::DarkText);
        ImGui::Text(u8"Cập nhật thông tin cho giải đấu: %s", giaiDangSua_.maGiai.c_str());
        ImGui::PopStyleColor();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // Tên giải
        char tenBuf[128];
        std::snprintf(tenBuf, sizeof(tenBuf), "%s", giaiDangSua_.tenGiai.c_str());
        ImGui::SetNextItemWidth(380.0f);
        if (ImGui::InputText(u8"Tên giải đấu", tenBuf, sizeof(tenBuf))) {
            giaiDangSua_.tenGiai = tenBuf;
        }
        ImGui::Spacing();

        // Ngày bắt đầu / kết thúc
        Widgets::DatePicker(
            u8"Ngày bắt đầu", "##edit_dp_start",
            giaiDangSua_.ngayBatDau, nullptr, true
        );
        Widgets::DatePicker(
            u8"Ngày kết thúc", "##edit_dp_end",
            giaiDangSua_.ngayKetThuc, nullptr, true
        );
        ImGui::Spacing();

        // Sân bóng
        char sanBuf[32];
        std::snprintf(sanBuf, sizeof(sanBuf), "%s", giaiDangSua_.maSan.c_str());
        ImGui::SetNextItemWidth(180.0f);
        if (ImGui::InputText(u8"Mã sân", sanBuf, sizeof(sanBuf))) {
            giaiDangSua_.maSan = sanBuf;
        }

        Widgets::InputText(u8"Khung giờ mỗi ngày (HH:MM - HH:MM)", "##edit_time_slot",
                           giaiDangSua_.khungGio);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if (Widgets::NutChinh(u8"Lưu thay đổi", ImVec2(130.0f, 32.0f))) {
            auto kq = GUI::App::Facade::getInstance().suaGiaiDau(giaiDangSua_);
            if (kq.ok) {
                reloadViewModel();
                ImGui::CloseCurrentPopup();
            } else {
                Widgets::ToastLoi(kq.loi);
            }
        }

        ImGui::SameLine(0.0f, 12.0f);

        if (Widgets::NutPhu(u8"Đóng", ImVec2(90.0f, 32.0f))) {
            ImGui::CloseCurrentPopup();
        }

        Widgets::EndModal();
    }
}

void GiaiScreen::renderModalHuyGiai() {
    std::string noiDung = u8"Bạn có chắc chắn muốn hủy bỏ giải đấu " + maGiaiCanHuy_ +
                          u8". Thao tác này sẽ giải phóng toàn bộ khung giờ của sân bóng.";

    Widgets::ModalXacNhan(
        u8"Xác nhận hủy giải đấu",
        noiDung.c_str(),
        [this]() {
            auto kq = GUI::App::Facade::getInstance().huyGiaiDau(maGiaiCanHuy_);
            if (kq.ok) {
                reloadViewModel();
            } else {
                Widgets::ToastLoi(kq.loi);
            }
        },
        u8"Xác nhận hủy",
        u8"Đóng",
        true // Nút đỏ nguy hiểm
    );
}

}  // namespace GUI::Screens::Owner
