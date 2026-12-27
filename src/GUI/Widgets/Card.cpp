#include "GUI/Widgets/Card.h"
#include "GUI/Theme/Fonts.h"
#include "GUI/Theme/Theme.h"
#include <algorithm>
#include <imgui.h>

namespace Widgets {

void Card(const char* id, const char* tieuDe, const std::function<void()>& noiDung) {
    Card(id, tieuDe, 16.0f, 12.0f, noiDung);
}

void Card(const char* id, const char* tieuDe, float paddingX, float paddingY,
          const std::function<void()>& noiDung) {
    // LÝ DO CHỌN: Child giới hạn vùng nội dung thật ở cả hai biên, tự đo chiều cao
    // theo nội dung. Không vẽ nền thủ công bên ngoài item hoặc dùng splitter lồng nhau.
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    paddingX = std::clamp(paddingX, 0.0f, std::max(0.0f, (width - 24.0f) / 2));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(paddingX, paddingY));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, GUI::Theme::Colors::Surface);
    ImGui::PushStyleColor(ImGuiCol_Border, GUI::Theme::Colors::Border);
    if (ImGui::BeginChild(id, ImVec2(width, 0), ImGuiChildFlags_Borders |
            ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysAutoResize)) {
        if (tieuDe && *tieuDe) {
            ImFont* title = GUI::Theme::getFonts().title;
            if (title) ImGui::PushFont(title);
            ImGui::TextWrapped("%s", tieuDe);
            if (title) ImGui::PopFont();
            ImGui::Spacing();
        }
        noiDung();
    }
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
}

}  // namespace Widgets
