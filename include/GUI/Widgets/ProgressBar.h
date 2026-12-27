#pragma once

#include <imgui.h>
#include "GUI/Theme/Theme.h"

namespace Widgets {

// LÝ DO CHỌN: ProgressBar hiển thị giá trị liên tục,
// nhãn giá trị đặt riêng.
void ProgressBar(
    float tyLe,
    const char* nhanTuyChon = nullptr,
    const ImVec2& kichThuoc = ImVec2(-1.0f, 30.0f),
    const ImVec4& mauThanh = GUI::Theme::Colors::GrassGreen
);

}  // namespace Widgets