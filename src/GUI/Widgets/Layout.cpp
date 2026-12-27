#include "GUI/Widgets/Layout.h"

#include <algorithm>
#include <imgui_internal.h>
#include <string>

namespace Widgets {

void BeginNoiDungHep(const char* id, float beRongToiDa) {
    const float availableWidth = ImGui::GetContentRegionAvail().x;
    const float width = std::max(1.0f, std::min(availableWidth, beRongToiDa));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (availableWidth - width) * 0.5f));
    ImGui::BeginChild(id, ImVec2(width, 0), ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysAutoResize);
}

void EndNoiDungHep() { ImGui::EndChild(); }

void BeginCot(const char* id, float beRong) {
    ImGui::BeginChild(id, ImVec2(std::max(1.0f, beRong), 0),
                      ImGuiChildFlags_AutoResizeY | ImGuiChildFlags_AlwaysAutoResize);
}

void EndCot() { ImGui::EndChild(); }

void HaiCot(const char* id, float minTrai, float minPhai, float rongPhai,
            const std::function<void()>& trai, const std::function<void()>& phai) {
    ImGui::PushID(id);
    constexpr float gap = 16.0f;
    const float avail = ImGui::GetContentRegionAvail().x;
    if (avail >= minTrai + minPhai + gap) {
        const float right = std::clamp(rongPhai, minPhai, avail - minTrai - gap);
        BeginCot("left", avail - right - gap); trai(); EndCot();
        ImGui::SameLine(0, gap);
        BeginCot("right", right); phai(); EndCot();
    } else {
        BeginCot("left", avail); trai(); EndCot();
        BeginCot("right", avail); phai(); EndCot();
    }
    ImGui::PopID();
}

bool CungHangNeuVua(float rong, float gap) {
    const float spacing = gap < 0 ? ImGui::GetStyle().ItemSpacing.x : gap;
    const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    if (ImGui::GetItemRectMax().x + spacing + rong <= right + 0.1f) {
        ImGui::SameLine(0, spacing);
        return true;
    }
    return false;
}

float RongVua(float requested) {
    const float avail = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    return requested <= 0 ? avail : std::min(requested, avail);
}

void TextFit(const char* text, float width, float align) {
    if (!text) text = "";
    width = RongVua(width);
    std::string shown(text);
    const float full = ImGui::CalcTextSize(text).x;
    if (full > width) {
        const std::string ellipsis = u8"…";
        while (!shown.empty() && ImGui::CalcTextSize((shown + ellipsis).c_str()).x > width) {
            size_t pos = shown.size() - 1;
            while (pos > 0 && (static_cast<unsigned char>(shown[pos]) & 0xC0) == 0x80) --pos;
            shown.resize(pos);
        }
        shown += ellipsis;
    }
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float offset = std::max(0.0f, (width - ImGui::CalcTextSize(shown.c_str()).x) * align);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->PushClipRect(pos, ImVec2(pos.x + width, pos.y + ImGui::GetTextLineHeight()), true);
    dl->AddText(ImVec2(pos.x + offset, pos.y), ImGui::GetColorU32(ImGuiCol_Text), shown.c_str());
    dl->PopClipRect();
    ImGui::Dummy(ImVec2(width, ImGui::GetTextLineHeight()));
    if (full > width && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", text);
}

float TyLeBang() {
    return std::max(1.0f, ImGui::GetFontSize() / 17.0f);
}
float ChieuCaoHangBang() {
    return std::max(44.0f, ImGui::GetFrameHeight() + 2 * ImGui::GetStyle().CellPadding.y);
}
void CanGiuaCot(float itemWidth) {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
        std::max(0.0f, (ImGui::GetContentRegionAvail().x - itemWidth) * 0.5f));
}

void CanGiuaHang(float itemHeight, float rowHeight) {
    // LÝ DO CHỌN: Tâm dọc theo chiều cao hàng thật, kể cả hàng có chữ xuống dòng.
    if (rowHeight <= 0) {
        const auto* table = ImGui::GetCurrentTable();
        rowHeight = table && table->IsInsideRow ? table->RowMinHeight : 44.0f;
    }
    const float offset = std::max(0.0f, (rowHeight - 2 * ImGui::GetStyle().CellPadding.y - itemHeight) * 0.5f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + offset);
}

}  // namespace Widgets
