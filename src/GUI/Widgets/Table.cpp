#include "GUI/Widgets/Table.h"

#include <algorithm>
#include <cmath>
#include <cstring>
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

namespace {
// Tách từng dòng theo font đang dùng, không cắt giữa byte của ký tự tiếng Việt.
std::vector<std::string> wrapLines(const char* text, float width) {
    std::vector<std::string> lines;
    const char* p = text ? text : "";
    const char* end = p + std::strlen(p);
    auto* font = ImGui::GetFont();
    const float scale = ImGui::GetFontSize() / font->FontSize;
    width = std::max(width, 1.0f);
    do {
        const char* stop = std::find(p, end, '\n');
        if (p == stop) {
            lines.emplace_back();
        } else {
            while (p < stop) {
                const char* next = font->CalcWordWrapPositionA(scale, p, stop, width);
                if (next <= p) {
                    next = p + 1;
                    while (next < stop && (static_cast<unsigned char>(*next) & 0xc0) == 0x80) ++next;
                }
                const char* last = next;
                while (last > p && (last[-1] == ' ' || last[-1] == '\t' || last[-1] == '\r')) --last;
                lines.emplace_back(p, last);
                p = next;
                while (p < stop && (*p == ' ' || *p == '\t')) ++p;
            }
        }
        if (stop == end) break;
        p = stop + 1;
    } while (true);
    return lines;
}
float lineBlockHeight(size_t lines) {
    return ImGui::GetTextLineHeight() + (lines - 1) * ImGui::GetTextLineHeightWithSpacing();
}
bool isAction(const TableColumn& col) {
    return col.tenCot == u8"Hành động" || col.tenCot == u8"Thao tác";
}
ImGuiTableColumnFlags lockedFlags(const TableColumn& col) {
    auto flags = col.flags;
    if (isAction(col)) flags |= ImGuiTableColumnFlags_NoSort;
    return (flags & ~ImGuiTableColumnFlags_WidthMask_) | ImGuiTableColumnFlags_WidthStretch |
        ImGuiTableColumnFlags_NoResize | ImGuiTableColumnFlags_NoReorder | ImGuiTableColumnFlags_NoHide;
}
}

void TextCell(const char* text, float align, bool wrap) {
    if (!text) text = "";
    if (!wrap) {
        CanGiuaHang(ImGui::GetTextLineHeight());
        TextFit(text, 0.0f, align);
        return;
    }
    const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const auto lines = wrapLines(text, width);
    const float height = lineBlockHeight(lines.size());
    CanGiuaHang(height);
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    auto* dl = ImGui::GetWindowDrawList();
    dl->PushClipRect(origin, ImVec2(origin.x + width, origin.y + height), true);
    for (size_t i = 0; i < lines.size(); ++i) {
        const float offset = std::max(0.0f, (width - ImGui::CalcTextSize(lines[i].c_str()).x) * align);
        dl->AddText(ImVec2(origin.x + offset, origin.y + i * ImGui::GetTextLineHeightWithSpacing()),
                    ImGui::GetColorU32(ImGuiCol_Text), lines[i].c_str());
    }
    dl->PopClipRect();
    ImGui::Dummy(ImVec2(width, height));
}

bool BeginDataTable(const char* id, const std::vector<TableColumn>& cols,
                    ImGuiTableFlags flags, float scrollHeight, bool scrollY,
                    std::vector<float>* cellWidths) {
    if (cols.empty()) return false;
    // LÝ DO CHỌN: Tất cả cột dùng weight ổn định ở cả hai chế độ. Mỗi cột
    // có độ rộng tối thiểu độc lập; chỉ phân bổ phần còn dư sau khi đáp ứng toàn bộ cột.
    flags &= ~(ImGuiTableFlags_Resizable | ImGuiTableFlags_Reorderable | ImGuiTableFlags_Hideable |
        ImGuiTableFlags_SizingMask_ | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
        ImGuiTableFlags_NoPadOuterX | ImGuiTableFlags_NoPadInnerX);
    flags |= ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_PadOuterX;
    const bool sortable = (flags & ImGuiTableFlags_Sortable) != 0;
    const float fontScale = TyLeBang();
    const auto& style = ImGui::GetStyle();
    std::vector<float> widths;
    std::vector<bool> flex;
    float contentMin = 0.0f, flexMin = 0.0f;
    for (const auto& col : cols) {
        const float arrow = sortable && !(lockedFlags(col) & ImGuiTableColumnFlags_NoSort)
                          ? ImGui::GetFontSize() + style.FramePadding.x : 0.0f;
        float w = std::ceil(std::max({col.chieuRong * fontScale, 72.0f * fontScale,
                                    ImGui::CalcTextSize(col.tenCot.c_str()).x + 2.0f * arrow + 8.0f}));
        if (col.tenCot == u8"Trạng thái")
            w = std::max(w, ImGui::CalcTextSize(u8"Ngừng hoạt động").x + 36.0f * fontScale);
        if (isAction(col)) w = std::max(w, 124.0f * fontScale);
        const bool stretch = !(col.flags & ImGuiTableColumnFlags_WidthFixed);
        widths.push_back(w);
        flex.push_back(stretch);
        contentMin += w;
        if (stretch) flexMin += w;
    }
    // PadOuterX + padding hai bên mỗi cột + đường kẻ, kể cả cột ngoài cùng.
    const float spacing = 2.0f * style.CellPadding.x * cols.size()
        + ((flags & ImGuiTableFlags_BordersInnerV) ? static_cast<float>(cols.size() - 1) : 0.0f)
        + ((flags & ImGuiTableFlags_BordersOuterV) ? 2.0f : 0.0f);
    const float minWidth = std::ceil(contentMin + spacing);
    const float available = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    // Dự trù thanh cuộn dọc trước, tránh tình trạng viewport chỉ thiếu vài pixel ở cột cuối.
    const bool scrollX = minWidth > available - (scrollY ? style.ScrollbarSize : 0.0f);
    if (scrollX) {
        flags |= ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY;
        ImGui::TextDisabled(u8"Cuộn ngang để xem các cột còn lại.");
    } else if (scrollY) {
        flags |= ImGuiTableFlags_ScrollY;
    }
    const float extra = scrollX ? 0.0f : std::max(0.0f, available - spacing -
        (scrollY ? style.ScrollbarSize : 0.0f) - contentMin);
    for (size_t i = 0; i < cols.size(); ++i) {
        if (flexMin == 0.0f) widths[i] += extra * widths[i] / contentMin;
        else if (flex[i]) widths[i] += extra * widths[i] / flexMin;
    }
    // LÝ DO CHỌN: inner_width xác định đúng canvas cuộn, không dùng lại WidthRequest
    // kiểu fixed từ frame khác; toàn bộ cột cuối phải nằm trong phạm vi scrollbar.
    const bool scrolling = scrollX || scrollY;
    if (!ImGui::BeginTable(id, static_cast<int>(cols.size()), flags,
            ImVec2(0.0f, scrolling ? std::max(scrollHeight, 80.0f) : 0.0f),
            scrollX ? minWidth : 0.0f)) return false;
    for (size_t i = 0; i < cols.size(); ++i)
        ImGui::TableSetupColumn(cols[i].tenCot.c_str(), lockedFlags(cols[i]), widths[i]);
    if (scrolling) {
        // Không đóng băng cột đầu nếu vùng còn lại không đủ cho một cột nội dung.
        const bool freezeFirst = scrollX && cols.size() > 1 && available > widths[0] + 160.0f;
        ImGui::TableSetupScrollFreeze(freezeFirst ? 1 : 0, 1);
    }
    if (cellWidths) cellWidths->assign(cols.size(), 1.0f);
    ImGui::TableNextRow(ImGuiTableRowFlags_Headers, ImGui::GetTextLineHeight() + 2 * style.CellPadding.y);
    for (size_t i = 0; i < cols.size(); ++i) {
        const bool visible = ImGui::TableSetColumnIndex(static_cast<int>(i));
        const float width = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        if (cellWidths) (*cellWidths)[i] = width;
        if (!visible) continue;
        const auto* label = cols[i].tenCot.c_str();
        const float labelWidth = ImGui::CalcTextSize(label).x;
        const float arrow = sortable && !(lockedFlags(cols[i]) & ImGuiTableColumnFlags_NoSort)
                            ? ImGui::GetFontSize() + style.FramePadding.x : 0.0f;
        // TableHeader vẫn có hitbox toàn ô, mũi tên và logic sort gốc.
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() +
            std::max(0.0f, std::min((width - labelWidth) * 0.5f, width - labelWidth - arrow)));
        ImGui::PushID(static_cast<int>(i));
        ImGui::TableHeader(label);
        ImGui::PopID();
    }
    return true;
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

    const float rowHeight = ChieuCaoHangBang();
    const float height = std::min(440.0f, (end - start + 1) * rowHeight + 28.0f);
    std::vector<float> cellWidths;
    if (BeginDataTable("##main_table", cols,
            ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Sortable | extraFlags,
            height, false, &cellWidths)) {
        if (auto* specs = ImGui::TableGetSortSpecs(); specs && specs->SpecsCount > 0 && specs->SpecsDirty) {
            state.cotSapXep = specs->Specs[0].ColumnIndex;
            state.sapXepTangDan = specs->Specs[0].SortDirection == ImGuiSortDirection_Ascending;
            specs->SpecsDirty = false;
        }
        if (state.cotSapXep >= 0 && state.cotSapXep < static_cast<int>(cols.size()) &&
            !(lockedFlags(cols[state.cotSapXep]) & ImGuiTableColumnFlags_NoSort)) {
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
            float actualRowHeight = rowHeight;
            for (size_t c = 0; c < cols.size() && c < row.oDuLieu.size(); ++c) {
                if (cols[c].wrap)
                    actualRowHeight = std::max(actualRowHeight,
                        lineBlockHeight(wrapLines(row.oDuLieu[c].c_str(), cellWidths[c]).size()) +
                        2 * ImGui::GetStyle().CellPadding.y);
            }
            ImGui::TableNextRow(ImGuiTableRowFlags_None, actualRowHeight);
            if (onDongClicked && state.idDangChon == row.id)
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_HeaderActive));
            for (size_t c = 0; c < cols.size(); ++c) {
                if (!ImGui::TableSetColumnIndex(static_cast<int>(c))) continue;
                if (c == 0 && onDongClicked) {
                    const ImVec2 cursor = ImGui::GetCursorScreenPos();
                    if (ImGui::Selectable("##row", false, ImGuiSelectableFlags_SpanAllColumns |
                            ImGuiSelectableFlags_AllowOverlap,
                            ImVec2(0, actualRowHeight - 2 * ImGui::GetStyle().CellPadding.y))) {
                        state.idDangChon = row.id;
                        clickedRow = row;
                    }
                    ImGui::SetCursorScreenPos(cursor);
                }
                if (customRenderCell) customRenderCell(row, static_cast<int>(c));
                else TextCell(c < row.oDuLieu.size() ? row.oDuLieu[c].c_str() : "", cols[c].align, cols[c].wrap);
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
