#pragma once
#include <imgui.h>
#include <string>
#include <vector>
#include "Venue/VenueRecords.h"

namespace Widgets {
// LÝ DO CHỌN: dùng chung dropdown theo mã cơ sở, không đọc file trong render.
inline bool FacilityPicker(const char* id, const std::vector<VenueFacilityRecord>& facilities,
                           std::string& selected, bool allowAll = false) {
    std::string preview = allowAll && selected.empty() ? u8"Tất cả cơ sở" : u8"Chọn cơ sở";
    const auto label = [](const VenueFacilityRecord& f) {
        return f.name + " (" + f.facilityKey() + ")" + (f.active ? "" : u8" - Ngừng hoạt động");
    };
    for (const auto& f : facilities) if (f.facilityKey() == selected) preview = label(f);
    ImGui::TextUnformatted(u8"Cơ sở sân bóng");
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    bool changed = false;
    if (ImGui::BeginCombo(id, preview.c_str())) {
        if (allowAll && ImGui::Selectable(u8"Tất cả cơ sở", selected.empty())) {
            selected.clear(); changed = true;
        }
        for (const auto& f : facilities) {
            ImGui::PushID(f.facilityKey().c_str());
            if (ImGui::Selectable(label(f).c_str(), selected == f.facilityKey())) {
                selected = f.facilityKey(); changed = true;
            }
            ImGui::PopID();
        }
        ImGui::EndCombo();
    }
    return changed;
}
}
