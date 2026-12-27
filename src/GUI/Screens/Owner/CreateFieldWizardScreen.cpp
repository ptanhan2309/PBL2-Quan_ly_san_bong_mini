#include "GUI/Screens/Owner/CreateFieldWizardScreen.h"

#include <algorithm>
#include <cstring>
#include <imgui.h>

#include "Account/Owner.h"
#include "GUI/App/Facade.h"
#include "GUI/App/Session.h"
#include "GUI/Theme/Theme.h"
#include "GUI/Theme/Fonts.h"
#include "GUI/Widgets/Badge.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/InputFields.h"
#include "GUI/Widgets/Modal.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/StepIndicator.h"
#include "GUI/Widgets/Toast.h"
#include "GUI/Widgets/TimePicker.h"

namespace GUI::Screens::Owner {

CreateFieldWizardScreen::CreateFieldWizardScreen(std::function<void()> onHoanTat)
    : onHoanTatCallback_(std::move(onHoanTat)) {}

void CreateFieldWizardScreen::onEnter() {
    currentStep_ = 1;
    counts_[0] = 1; counts_[1] = counts_[2] = 0;
    rates_[0] = 200000; rates_[1] = 300000; rates_[2] = 500000;
    diaChi_.clear(); gioMo_ = "06:00"; gioDong_ = "23:00";
    cho60_ = cho90_ = true;
    danhSachMaSanVuaTao_.clear();

    quyDinh_ = u8"1. Vui lòng mang giày thể thao chuyên dụng (đế cao su TF hoặc IC).\n"
               u8"2. Nghiêm cấm hút thuốc lá và mang kẹo cao su vào mặt sân cỏ.\n"
               u8"3. Có mặt trước giờ thi đấu 10 phút để nhận sân đúng lịch.\n"
               u8"4. Giữ gìn vệ sinh chung và bảo quản trang thiết bị bóng, lưới.";

    User* user = GUI::App::Session::getInstance().getUser();
    sdtChuSan_ = user ? user->get_phone_number() : "";
    tenCoSo_.clear();
}

void CreateFieldWizardScreen::onExit() {
}

void CreateFieldWizardScreen::render() {
    // Tiêu đề trang đã có ở thanh trên nên thẻ không lặp lại; form giới hạn bề rộng để dễ đọc.
    Widgets::BeginNoiDungHep("##wizard_wrap", 1440.0f);
    Widgets::Card("card_create_field_wizard", "", [this]() {
        renderProgressBar();
        ImGui::Spacing();
        ImGui::Spacing();

        switch (currentStep_) {
            case 1:
                renderStep1CoSo();
                break;
            case 2:
                renderStep2SoLuong();
                break;
            case 3:
                renderStep3GioVaGia();
                break;
            case 4:
                renderStep4XacNhan();
                break;
            default:
                break;
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        renderNavigationButtons();
    });
    Widgets::EndNoiDungHep();

}

void CreateFieldWizardScreen::renderProgressBar() {
    Widgets::ThanhCacBuoc(
        {u8"Cơ sở", u8"Số lượng sân", u8"Giờ và giá", u8"Xác nhận"},
        currentStep_);
}

void CreateFieldWizardScreen::renderStep1CoSo() {
    ImGui::TextUnformatted(u8"Thông tin cụm sân mới");
    Widgets::InputText(u8"Tên cơ sở:", "wz_facility_name", tenCoSo_);
    Widgets::InputText(u8"Địa chỉ:", "wz_facility_address", diaChi_);
    Widgets::InputPhone(u8"Số điện thoại liên hệ:", "wz_facility_phone", sdtChuSan_);
    ImGui::TextWrapped(u8"Cơ sở mới có danh sách sân, giờ hoạt động và bảng giá riêng.");
}

void CreateFieldWizardScreen::renderStep2SoLuong() {
    ImGui::TextUnformatted(u8"Số lượng sân theo từng loại (0–100)");
    static const char* labels[] = {u8"Sân 5 người", u8"Sân 7 người", u8"Sân 11 người"};
    for (int i = 0; i < 3; ++i) {
        ImGui::PushID(i);
        ImGui::SetNextItemWidth(180.0f);
        ImGui::InputInt(labels[i], &counts_[i], 1, 5);
        counts_[i] = std::clamp(counts_[i], 0, 100);
        ImGui::PopID();
    }
    ImGui::Text(u8"Tổng số sân: %d", counts_[0] + counts_[1] + counts_[2]);
}

void CreateFieldWizardScreen::renderStep3GioVaGia() {
    Widgets::TimePicker(u8"Giờ mở cửa:", "wz_open", gioMo_);
    Widgets::TimePicker(u8"Giờ đóng cửa:", "wz_close", gioDong_);
    ImGui::Checkbox(u8"Cho thuê ca 60 phút", &cho60_);
    ImGui::Checkbox(u8"Cho thuê ca 90 phút", &cho90_);
    ImGui::Spacing();
    ImGui::TextUnformatted(u8"Giá khởi tạo theo giờ (VNĐ), có thể chỉnh riêng sau khi tạo");
    static const char* labels[] = {u8"Sân 5 người", u8"Sân 7 người", u8"Sân 11 người"};
    for (int i = 0; i < 3; ++i) {
        ImGui::PushID(i);
        ImGui::SetNextItemWidth(240.0f);
        ImGui::InputInt(labels[i], &rates_[i], 10000, 50000);
        ImGui::PopID();
    }
}

void CreateFieldWizardScreen::renderStep4XacNhan() {
    ImGui::TextWrapped(u8"Cơ sở: %s", tenCoSo_.c_str());
    ImGui::TextWrapped(u8"Địa chỉ: %s", diaChi_.c_str());
    ImGui::Text(u8"Liên hệ: %s", sdtChuSan_.c_str());
    ImGui::Text(u8"Sân 5: %d | Sân 7: %d | Sân 11: %d", counts_[0], counts_[1], counts_[2]);
    ImGui::Text(u8"Giờ hoạt động: %s – %s", gioMo_.c_str(), gioDong_.c_str());
    ImGui::TextUnformatted(u8"Quy định sử dụng chung cho các sân mới:");
    char buf[2048] = {};
    std::strncpy(buf, quyDinh_.c_str(), sizeof(buf)-1);
    if (ImGui::InputTextMultiline("##rules", buf, sizeof(buf),
            ImVec2(std::max(100.0f, ImGui::GetContentRegionAvail().x), 150.0f))) quyDinh_ = buf;
}

void CreateFieldWizardScreen::renderNavigationButtons() {
    constexpr float kChieuCaoNut = 46.0f;
    const float btnW = 120.0f;
    const float confirmW = currentStep_ == 4 ? 180.0f : btnW;
    const float spacing = ImGui::GetStyle().ItemSpacing.x;

    // Tính trước mép phải của hàng để cả ba nút nằm trên cùng một dòng:
    // "Hủy bỏ" bên trái, "Quay lại" + "Tiếp tục" bên phải.
    const float rowStartX = ImGui::GetCursorPosX();
    const float rightEdgeX = rowStartX + ImGui::GetContentRegionAvail().x;
    const float rightGroupWidth = btnW + confirmW + spacing;

    if (Widgets::NutPhu(u8"Hủy bỏ", ImVec2(btnW, kChieuCaoNut))) {
        if (onHoanTatCallback_) {
            onHoanTatCallback_();
        }
    }

    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), rightEdgeX - rightGroupWidth));

    // Nút Quay lại
    ImGui::BeginDisabled(currentStep_ <= 1);
    if (Widgets::NutPhu(u8"Quay lại", ImVec2(btnW, kChieuCaoNut))) {
        if (currentStep_ > 1) {
            currentStep_--;
        }
    }
    ImGui::EndDisabled();

    ImGui::SameLine();

    // Nút Tiếp tục / Xác nhận tạo sân
    if (currentStep_ < 4) {
        if (Widgets::NutChinh(u8"Tiếp tục", ImVec2(btnW, kChieuCaoNut))) {
            currentStep_++;
        }
    } else {
        if (Widgets::NutChinh(u8"Tạo cụm sân", ImVec2(confirmW, kChieuCaoNut))) {
            VenueFacilityRecord f;
            f.name = tenCoSo_; f.address = diaChi_; f.phone = sdtChuSan_;
            f.openTime = gioMo_; f.closeTime = gioDong_; f.allows60Minutes = cho60_; f.allows90Minutes = cho90_;
            const long long rates[] = {rates_[0], rates_[1], rates_[2]};
            auto kq = GUI::App::Facade::getInstance().taoCumSan(f, counts_, rates, quyDinh_, danhSachMaSanVuaTao_);
            if (kq.ok) {
                Widgets::ToastThanhCong(u8"Đã tạo cụm sân mới.");
                if (onHoanTatCallback_) onHoanTatCallback_();
            } else {
                // Trước đây lỗi bị bỏ qua im lặng, người dùng bấm xong không thấy gì.
                Widgets::ToastLoi(kq.loi.empty() ? u8"Không thể tạo sân bóng." : kq.loi);
            }
        }
    }
}

}  // namespace GUI::Screens::Owner
