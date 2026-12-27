#include "GUI/Widgets/Modal.h"

#include <algorithm>
#include <string>
#include <unordered_set>
#include <imgui.h>
#include "GUI/Theme/Fonts.h"
#include "GUI/Theme/Theme.h"
#include "GUI/Widgets/Button.h"

namespace Widgets {

static std::unordered_set<std::string> s_PendingModals;

void MoModalXacNhan(const char* tieuDe) {
    if (tieuDe != nullptr && tieuDe[0] != '\0') {
        s_PendingModals.insert(tieuDe);
    }
}

bool KiemTraVaMoModal(const char* tieuDe) {
    if (tieuDe != nullptr && tieuDe[0] != '\0') {
        auto it = s_PendingModals.find(tieuDe);
        if (it != s_PendingModals.end()) {
            ImGui::OpenPopup(tieuDe);
            s_PendingModals.erase(it);
            return true;
        }
    }
    return false;
}

bool BeginModal(const char* tieuDe, float width) {
    KiemTraVaMoModal(tieuDe);
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    width = std::max(1.0f, std::min(width, vp->WorkSize.x - 32.0f));
    const float maxHeight = std::max(80.0f, vp->WorkSize.y - 32.0f);
    // LÝ DO CHỌN: Ràng buộc X ở mọi frame, auto-fit chỉ thay đổi Y.
    ImGui::SetNextWindowSizeConstraints(ImVec2(width, 0), ImVec2(width, maxHeight));
    ImGui::SetNextWindowSize(ImVec2(width, 0), ImGuiCond_Always);
    ImGui::SetNextWindowPos(vp->GetWorkCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20, 16));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
    if (ImGui::BeginPopupModal(tieuDe, nullptr, ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings))
        return true;
    ImGui::PopStyleVar(2);
    return false;
}

void EndModal() {
    ImGui::EndPopup();
    ImGui::PopStyleVar(2);
}

bool ModalXacNhan(
    const char* tieuDe,
    const char* noiDung,
    const std::function<void()>& onDongY,
    const char* labelDongY,
    const char* labelHuy,
    bool laNguyHiem
) {
    bool daDongY = false;

    if (BeginModal(tieuDe, 480.0f)) {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::TextSecondary);
        ImGui::TextWrapped("%s", noiDung ? noiDung : "");
        ImGui::PopStyleColor();
        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Separator, GUI::Theme::Colors::Border);
        ImGui::Separator();
        ImGui::PopStyleColor();
        ImGui::Spacing();

        // Căn nút bấm sang bên phải
        float buttonWidth = std::min(160.0f, (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f);
        float totalButtonsWidth = buttonWidth * 2.0f + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - totalButtonsWidth));

        if (NutPhu(labelHuy, ImVec2(buttonWidth, 36.0f))) {
            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();

        bool clickedConfirm = laNguyHiem
            ? NutNguyHiem(labelDongY, ImVec2(buttonWidth, 36.0f))
            : NutChinh(labelDongY, ImVec2(buttonWidth, 36.0f));

        if (clickedConfirm) {
            if (onDongY) {
                onDongY();
            }
            daDongY = true;
            ImGui::CloseCurrentPopup();
        }

        EndModal();
    }
    return daDongY;
}

}  // namespace Widgets
