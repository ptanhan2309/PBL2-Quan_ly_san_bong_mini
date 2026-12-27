#include "GUI/Widgets/ProgressBar.h"

#include <algorithm>
#include <cstdio>
#include <string>

namespace Widgets {

void ProgressBar(
    float tyLe,
    const char* nhanTuyChon,
    const ImVec2& kichThuoc,
    const ImVec4& mauThanh
) {
    // LÝ DO CHỌN: Giá trị liên tục, nhãn riêng để không che phần tô màu.
    const float width = std::max(1.0f, std::min(kichThuoc.x > 0 ? kichThuoc.x : ImGui::GetContentRegionAvail().x,
                                               ImGui::GetContentRegionAvail().x));
    const float height = kichThuoc.y > 0 ? kichThuoc.y : 16.0f;
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, mauThanh);
    ImGui::ProgressBar(std::clamp(tyLe, 0.0f, 1.0f), ImVec2(width, height), "");
    ImGui::PopStyleColor();
    if (nhanTuyChon && *nhanTuyChon) ImGui::TextUnformatted(nhanTuyChon);
}

}  // namespace Widgets
