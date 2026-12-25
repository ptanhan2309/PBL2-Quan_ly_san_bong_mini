#include "GUI/Screens/Renter/DatSanScreen.h"

#include <imgui.h>

#include "GUI/App/Facade.h"
#include "GUI/App/ViewFormat.h"
#include "GUI/Theme/Theme.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/Toast.h"
#include "Service/AvailabilityService.h"

namespace GUI::Screens::Renter {

using namespace GUI::App::ViewFormat;

// Chỉ tìm khi khách bấm, không chạy trong mỗi frame.
void DatSanScreen::timGoiY(const std::string& startTime) {
    gioMuonDat_ = startTime;
    loiGoiY_.clear();
    danhSachGoiY_.clear();
    const SuggestionRequest request{ownerIdChon_, maSanChon_, loaiSanChon_,
                                    ngayChon_, startTime, thoiLuongChon_};
    std::string error;
    if (!GUI::App::Facade::getInstance().goiYKhungGio(request, danhSachGoiY_, error)) {
        loiGoiY_ = error;
    }
}

// Hiện gợi ý trong cửa sổ pop-up ở giữa màn hình.
void DatSanScreen::renderGoiY() {
    if (gioMuonDat_.empty()) return;

    const char* title = u8"Gợi ý khung giờ##slot_suggestions";
    if (!ImGui::IsPopupOpen(title)) ImGui::OpenPopup(title);

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),
                            ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(500.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.0f, 20.0f));

    const SlotSuggestion* chosen = nullptr;
    const ImGuiWindowFlags flags = ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::BeginPopupModal(title, nullptr, flags)) {
        bool close = ImGui::IsKeyPressed(ImGuiKey_Escape);

        ImGui::TextWrapped(u8"Khung %s đã có người đặt.", gioMuonDat_.c_str());
        ImGui::Spacing();

        if (!loiGoiY_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::Danger);
            ImGui::TextWrapped("%s", loiGoiY_.c_str());
            ImGui::PopStyleColor();
        } else if (danhSachGoiY_.isEmpty()) {
            ImGui::TextWrapped(u8"Không còn giờ trống nào lệch trong 2 tiếng. Hãy thử ngày khác.");
        } else {
            ImGui::TextDisabled(u8"Bấm vào một phương án để đặt:");
            const int wanted = AvailabilityService::minutes(gioMuonDat_);
            for (auto* node = danhSachGoiY_.get_head(); node != nullptr; node = node->next) {
                const SlotSuggestion& item = node->data;
                std::string offset = u8"đúng giờ bạn chọn";
                if (item.offsetMinutes > 0) {
                    offset = (item.startMinutes > wanted ? u8"muộn hơn " : u8"sớm hơn ") +
                             std::to_string(item.offsetMinutes) + u8" phút";
                }
                const std::string label = item.fieldName + u8" · " + item.startTime +
                    " - " + item.endTime + "\n" + dinhDangTien(item.priceVnd) +
                    u8" · " + offset + "##" + item.fieldId + item.startTime;
                if (Widgets::NutPhu(label.c_str(), ImVec2(-1.0f, 58.0f))) {
                    chosen = &item;
                }
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 120.0f -
                             ImGui::GetStyle().WindowPadding.x);
        close |= Widgets::NutPhu(u8"Bỏ qua", ImVec2(120.0f, 36.0f));

        if (close || chosen != nullptr) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();

        if (close) gioMuonDat_.clear();
    }
    ImGui::PopStyleVar();

    // Sao chép trước khi chọn vì reloadSlots() xoá danh sách gợi ý.
    if (chosen != nullptr) {
        const SlotSuggestion copy = *chosen;
        gioMuonDat_.clear();
        chonGoiY(copy);
    }
}

void DatSanScreen::chonGoiY(const SlotSuggestion& suggestion) {
    maSanChon_ = suggestion.fieldId;
    tenSanChon_ = suggestion.fieldName;
    cacCaDangChon_.clear();
    reloadSlots();

    // Kiểm tra lại: khung gợi ý có thể vừa bị người khác đặt.
    for (auto* node = danhSachKhungGioTrong_.get_head(); node != nullptr; node = node->next) {
        const VenueSlotRecord& slot = node->data;
        if (slot.startTime == suggestion.startTime && slot.available && !slot.past) {
            cacCaDangChon_.push_back(slot);
            capNhatTongTien();
            buocHienTai_ = 4;
            return;
        }
    }
    capNhatTongTien();
    Widgets::ToastLoi(u8"Khung giờ này không còn trống, vui lòng chọn khung khác.");
}

}  // namespace GUI::Screens::Renter