#include "GUI/Widgets/Table.h"

#include <algorithm>
#include <codecvt>
#include <locale>
#include <sstream>
#include <optional>
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/InputFields.h"
#include "GUI/Theme/Theme.h"

namespace Widgets {

std::string TuKhoaThuong(const std::string& input) {
    // LÝ DO CHỌN: Case-fold Latin và các chữ hoa tiếng Việt theo codepoint,
    // không gọi tolower trên từng byte UTF-8. Giữ nguyên dấu để tìm chính xác.
    try {
        std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> cv;
        auto value = cv.from_bytes(input);
        for (auto& c : value) {
            if ((c >= U'A' && c <= U'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7)) c += 32;
            else if ((c >= 0x1EA0 && c <= 0x1EF8 && c % 2 == 0) ||
                     c == U'Ă' || c == U'Đ' || c == U'Ĩ' || c == U'Ũ' || c == U'Ơ' || c == U'Ư') ++c;
        }
        return cv.to_bytes(value);
    } catch (const std::range_error&) {
        return input;
    }
}

void TextCell(const char* text, float align, bool wrap) {
    if (wrap) {
        ImGui::TextWrapped("%s", text);
    } else {
        CanGiuaHang(ImGui::GetTextLineHeight());
        TextFit(text, 0.0f, align);
    }
}

namespace {
bool tryParseNumber(const std::string& s, double& out) {
    if (s.empty()) return false;
    std::stringstream ss(s);
    ss >> out;
    return !ss.fail() && ss.eof();
}
const std::string& sortKey(const TableRow& row, size_t col) {
    if (col < row.khoaSapXep.size() && !row.khoaSapXep[col].empty()) return row.khoaSapXep[col];
    if (col < row.oDuLieu.size()) return row.oDuLieu[col];
    static const std::string empty;
    return empty;
}
}

bool Table(const char* id, const std::vector<TableColumn>& cols,
           const std::vector<TableRow>& rows, TableState& state,
           const std::function<void(const TableRow&, int)>& customRenderCell,
           const std::function<void(const TableRow&)>& onDongClicked, ImGuiTableFlags extraFlags) {
    if (cols.empty()) return false;
    ImGui::PushID(id);
    std::optional<TableRow> clickedRow;
    const float avail = ImGui::GetContentRegionAvail().x;
    const std::string oldSearch = state.tuKhoaTimKiem;
    InputText(nullptr, "##table_search", state.tuKhoaTimKiem, nullptr, u8"Tìm kiếm nhanh...", RongVua(260));
    if (oldSearch != state.tuKhoaTimKiem) {
        state.trangHienTai = 1;
        state.idDangChon.clear();
    }
    if (!state.idDangChon.empty() &&
        std::none_of(rows.begin(), rows.end(), [&](const auto& row){ return row.id == state.idDangChon; }))
        state.idDangChon.clear();

    const std::string keyword = TuKhoaThuong(state.tuKhoaTimKiem);
    std::vector<size_t> indices;
    for (size_t i = 0; i < rows.size(); ++i) {
        if (keyword.empty() || std::any_of(rows[i].oDuLieu.begin(), rows[i].oDuLieu.end(),
            [&](const auto& cell){ return TuKhoaThuong(cell).find(keyword) != std::string::npos; }))
            indices.push_back(i);
    }

    const int total = static_cast<int>(indices.size());
    state.soDongMoiTrang = std::max(1, state.soDongMoiTrang);
    const int pages = std::max(1, (total + state.soDongMoiTrang - 1) / state.soDongMoiTrang);
    state.trangHienTai = std::clamp(state.trangHienTai, 1, pages);
    const int start = (state.trangHienTai - 1) * state.soDongMoiTrang;
    const int end = std::min(start + state.soDongMoiTrang, total);

    // LÝ DO CHỌN: Độ rộng tối thiểu tách khỏi weight; cột thao tác không được sort.
    std::vector<float> widths;
    std::vector<ImGuiTableColumnFlags> columnFlags;
    float minWidth = 0;
    bool anyStretch = false;
    for (const auto& col : cols) {
        auto flags = col.flags;
        const bool action = col.tenCot == u8"Hành động" || col.tenCot == u8"Thao tác";
        if (action) flags |= ImGuiTableColumnFlags_NoSort | ImGuiTableColumnFlags_NoReorder | ImGuiTableColumnFlags_NoResize;
        if (!(flags & (ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_WidthStretch)))
            flags |= ImGuiTableColumnFlags_WidthStretch;
        const bool stretch = (flags & ImGuiTableColumnFlags_WidthStretch) != 0;
        anyStretch |= stretch;
        float width = std::max({col.chieuRong, 72.0f, ImGui::CalcTextSize(col.tenCot.c_str()).x + 26});
        if (col.tenCot == u8"Trạng thái")
            width = std::max(width, ImGui::CalcTextSize(u8"Chờ xác nhận").x + 42);
        if (action) width = std::max(width, 124.0f);
        widths.push_back(width);
        columnFlags.push_back(flags);
        minWidth += width + 2 * ImGui::GetStyle().CellPadding.x;
    }

    const bool scroll = minWidth > avail;
    ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
        ImGuiTableFlags_Resizable | ImGuiTableFlags_Sortable |
        ImGuiTableFlags_NoSavedSettings | extraFlags;
    flags &= ~ImGuiTableFlags_SizingMask_;
    flags |= scroll ? (ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit) : ImGuiTableFlags_SizingStretchProp;
    if (scroll) ImGui::TextDisabled(u8"Cuộn ngang để xem các cột còn lại.");
    constexpr float rowHeight = 44.0f;
    const float height = scroll ? std::min(440.0f, (end - start + 1) * rowHeight + 28.0f) : 0.0f;
    if (ImGui::BeginTable("##main_table", static_cast<int>(cols.size()), flags,
                          ImVec2(0.0f, height), scroll ? minWidth : 0)) {
        for (size_t c = 0; c < cols.size(); ++c) {
            auto cf = columnFlags[c];
            if (scroll) {
                cf &= ~ImGuiTableColumnFlags_WidthStretch;
                cf |= ImGuiTableColumnFlags_WidthFixed;
            } else if (!anyStretch && c == cols.size() - 1 && !(cf & ImGuiTableColumnFlags_NoSort)) {
                cf &= ~ImGuiTableColumnFlags_WidthFixed;
                cf |= ImGuiTableColumnFlags_WidthStretch;
            }
            ImGui::TableSetupColumn(cols[c].tenCot.c_str(), cf,
                widths[c]);
        }
        if (scroll) ImGui::TableSetupScrollFreeze(1, 1);
        ImGui::TableHeadersRow();
        if (auto* specs = ImGui::TableGetSortSpecs(); specs && specs->SpecsCount > 0 && specs->SpecsDirty) {
            state.cotSapXep = specs->Specs[0].ColumnIndex;
            state.sapXepTangDan = specs->Specs[0].SortDirection == ImGuiSortDirection_Ascending;
            specs->SpecsDirty = false;
        }
        if (state.cotSapXep >= 0 && state.cotSapXep < static_cast<int>(cols.size()) &&
            !(columnFlags[state.cotSapXep] & ImGuiTableColumnFlags_NoSort)) {
            const size_t col = static_cast<size_t>(state.cotSapXep);
            std::stable_sort(indices.begin(), indices.end(), [&](size_t a, size_t b) {
                const auto& va = sortKey(rows[a], col); const auto& vb = sortKey(rows[b], col);
                double na = 0, nb = 0;
                const bool aNum = tryParseNumber(va, na), bNum = tryParseNumber(vb, nb);
                int cmp = 0;
                if (aNum != bNum) cmp = aNum ? -1 : 1;
                else if (aNum) cmp = (na > nb) - (na < nb);
                else { const auto sa = TuKhoaThuong(va), sb = TuKhoaThuong(vb); cmp = sa.compare(sb); }
                return state.sapXepTangDan ? cmp < 0 : cmp > 0;
            });
        }
        for (int i = start; i < end; ++i) {
            const auto& row = rows[indices[i]];
            ImGui::PushID(row.id.c_str());
            ImGui::TableNextRow(ImGuiTableRowFlags_None, rowHeight);
            if (onDongClicked && state.idDangChon == row.id)
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_HeaderActive));
            for (size_t c = 0; c < cols.size(); ++c) {
                if (!ImGui::TableSetColumnIndex(static_cast<int>(c))) continue;
                if (c == 0 && onDongClicked) {
                    const ImVec2 cursor = ImGui::GetCursorScreenPos();
                    if (ImGui::Selectable("##row", false, ImGuiSelectableFlags_SpanAllColumns |
                            ImGuiSelectableFlags_AllowOverlap,
                            ImVec2(0, rowHeight - 2 * ImGui::GetStyle().CellPadding.y))) {
                        state.idDangChon = row.id;
                        clickedRow = row;
                    }
                    ImGui::SetCursorScreenPos(cursor);
                }
                if (customRenderCell) customRenderCell(row, static_cast<int>(c));
                else TextCell(c < row.oDuLieu.size() ? row.oDuLieu[c].c_str() : "", cols[c].align);
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
    if (total == 0) {
        ImGui::Spacing();
        ImGui::TextDisabled("%s", rows.empty() ? u8"Chưa có dữ liệu." : u8"Không tìm thấy kết quả phù hợp.");
        if (!keyword.empty() && NutPhu(u8"Xóa từ khóa")) { state.tuKhoaTimKiem.clear(); state.trangHienTai = 1; }
    }
    ImGui::TextDisabled(u8"Hiển thị %d – %d trên tổng %d kết quả", total ? start + 1 : 0, end, total);
    if (pages > 1) {
        const std::string info = std::to_string(state.trangHienTai) + " / " + std::to_string(pages);
        const float nav = 4 * 32.0f + 4 * ImGui::GetStyle().ItemSpacing.x + ImGui::CalcTextSize(info.c_str()).x;
        CungHangNeuVua(nav);
        const float right = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;
        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), right - nav));
        ImGui::BeginDisabled(state.trangHienTai == 1);
        if (NutPhu("<<##first", ImVec2(32, 30))) state.trangHienTai = 1;
        ImGui::SameLine(); if (NutPhu("<##prev", ImVec2(32, 30))) --state.trangHienTai;
        ImGui::EndDisabled();
        ImGui::SameLine(); ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(info.c_str());
        ImGui::SameLine(); ImGui::BeginDisabled(state.trangHienTai == pages);
        if (NutPhu(">##next", ImVec2(32, 30))) ++state.trangHienTai;
        ImGui::SameLine(); if (NutPhu(">>##last", ImVec2(32, 30))) state.trangHienTai = pages;
        ImGui::EndDisabled();
    }
    ImGui::PopID();
    // LÝ DO CHỌN: Callback chạy sau EndTable; không giữ tham chiếu vector khi nạp lại.
    if (clickedRow && onDongClicked) onDongClicked(*clickedRow);
    return clickedRow.has_value();
}
}  // namespace Widgets
