#include "GUI/Widgets/SlotGrid.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "GUI/Theme/Theme.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/DatePicker.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/Table.h"

namespace Widgets {

namespace {

// Hàm tiện ích cộng/trừ ngày cho chuỗi dd/MM/yyyy
std::string thayDoiNgay(const std::string& dateStr, int deltaDays) {
    int d = 1, m = 1, y = 2026;
    if (dateStr.length() == 10 && dateStr[2] == '/' && dateStr[5] == '/') {
        try {
            d = std::stoi(dateStr.substr(0, 2));
            m = std::stoi(dateStr.substr(3, 2));
            y = std::stoi(dateStr.substr(6, 4));
        } catch (...) {
            return dateStr;
        }
    } else {
        return dateStr;
    }

    std::tm timeInfo{};
    timeInfo.tm_mday = d;
    timeInfo.tm_mon  = m - 1;
    timeInfo.tm_year = y - 1900;
    timeInfo.tm_isdst = -1;

    std::time_t tt = std::mktime(&timeInfo);
    if (tt == -1) return dateStr;

    tt += deltaDays * 86400; // 86400 giây = 1 ngày

    std::tm newTime{};
#if defined(_WIN32)
    localtime_s(&newTime, &tt);
#else
    localtime_r(&tt, &newTime);
#endif

    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << newTime.tm_mday << "/"
        << std::setfill('0') << std::setw(2) << (newTime.tm_mon + 1) << "/"
        << (newTime.tm_year + 1900);
    return oss.str();
}

}  // namespace

bool SlotGrid::Render(
    const char* id,
    std::string& ngayHienTai,
    const std::vector<std::string>& danhSachMaSan,
    const std::vector<std::string>& danhSachKhungGio,
    const std::map<std::pair<std::string, std::string>, SlotInfo>& maTranSlot,
    bool choPhepChon,
    const std::string& maSanDangChon,
    const std::string& khungGioDangChon,
    const std::function<void(const std::string&, const std::string&)>& onSlotClicked,
    bool allowBookedAction
) {
    ImGui::PushID(id);
    bool coThayDoi = false;

    // ==========================================
    // 1. THANH ĐIỀU HƯỚNG NGÀY & CHÚ GIẢI MÀU (Legend)
    // ==========================================
    ImGui::BeginGroup();

    // Nút lùi 1 ngày
    if (Widgets::NutPhu("<##prev_day", ImVec2(32.0f, 32.0f))) {
        ngayHienTai = thayDoiNgay(ngayHienTai, -1);
        coThayDoi = true;
    }
    ImGui::SameLine();

    // Nút tiến 1 ngày
    if (Widgets::NutPhu(">##next_day", ImVec2(32.0f, 32.0f))) {
        ngayHienTai = thayDoiNgay(ngayHienTai, 1);
        coThayDoi = true;
    }
    ImGui::SameLine();

    // DatePicker chọn ngày trực tiếp
    if (Widgets::DatePicker(
            nullptr, "##slot_date_picker", ngayHienTai, nullptr, true, 220.0f)) {
        coThayDoi = true;
    }

    ImGui::EndGroup();

    // Legend gets its own row on narrow desktop windows.
    // LÝ DO CHỌN: Legend ở hàng riêng để không phụ thuộc kích thước DatePicker.
    ImGui::BeginGroup();

    bool firstLegend = true;
    auto veChuGiai = [&firstLegend](const char* label, ImU32 mauNen, ImU32 mauVien) {
        if (!firstLegend) CungHangNeuVua(ImGui::CalcTextSize(label).x + 24, 12);
        firstLegend = false;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImVec2 p1 = ImVec2(p0.x + 14.0f, p0.y + 14.0f);
        dl->AddRectFilled(p0, p1, mauNen, 3.0f);
        dl->AddRect(p0, p1, mauVien, 3.0f, 0, 1.0f);
        ImGui::SetCursorScreenPos(ImVec2(p0.x + 20.0f, p0.y - 2.0f));
        ImGui::TextUnformatted(label);

    };

    veChuGiai(u8"Trống",
              GUI::Theme::Colors::toU32(ImVec4(0.88f, 0.96f, 0.91f, 1.0f)),
              GUI::Theme::Colors::toU32(GUI::Theme::Colors::GrassGreen));

    veChuGiai(u8"Đã đặt",
              GUI::Theme::Colors::toU32(ImVec4(0.86f, 0.92f, 0.99f, 1.0f)),
              GUI::Theme::Colors::toU32(GUI::Theme::Colors::Info));

    veChuGiai(u8"Giải đấu",
              GUI::Theme::Colors::toU32(ImVec4(0.93f, 0.89f, 0.98f, 1.0f)),
              GUI::Theme::Colors::toU32(ImVec4(0.43f, 0.25f, 0.65f, 1.0f)));
    veChuGiai(u8"Bảo trì",
              GUI::Theme::Colors::toU32(ImVec4(0.99f, 0.94f, 0.80f, 1.0f)),
              GUI::Theme::Colors::toU32(GUI::Theme::Colors::Warning));

    veChuGiai(u8"Đã qua",
              GUI::Theme::Colors::toU32(ImVec4(0.91f, 0.92f, 0.93f, 1.0f)),
              GUI::Theme::Colors::toU32(GUI::Theme::Colors::Gray));

    veChuGiai(u8"Chưa rõ", GUI::Theme::Colors::toU32(GUI::Theme::Colors::GrayHover),
                      GUI::Theme::Colors::toU32(GUI::Theme::Colors::Border));
    if (choPhepChon && !allowBookedAction) {
        veChuGiai(u8"Đang chọn",
                  GUI::Theme::Colors::toU32(ImVec4(1.0f, 0.96f, 0.85f, 1.0f)),
                  GUI::Theme::Colors::toU32(GUI::Theme::Colors::GoldAccent));
    }

    ImGui::EndGroup();

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    // ==========================================
    // 2. MA TRẬN KHUNG GIỜ x MÃ SÂN (SlotGrid Table)
    // ==========================================
    if (danhSachMaSan.empty() || danhSachKhungGio.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
        ImGui::TextUnformatted(u8"Chưa có dữ liệu sân bóng hoặc khung giờ.");
        ImGui::PopStyleColor();
        ImGui::PopID();
        return coThayDoi;
    }

    // LÝ DO CHỌN: Giới hạn số cột mỗi bảng dưới giới hạn 512 của Dear ImGui.
    // Cơ sở thông thường vẫn cuộn liên tục toàn bộ sân; chỉ chia trang khi quá 500 sân.
    constexpr size_t maxFieldsPerTable = 500;
    const int pages = static_cast<int>((danhSachMaSan.size() + maxFieldsPerTable - 1) / maxFieldsPerTable);
    auto* storage = ImGui::GetStateStorage();
    const ImGuiID pageId = ImGui::GetID("##field_page");
    int page = std::clamp(storage->GetInt(pageId, 0), 0, pages - 1);
    if (pages > 1) {
        ImGui::BeginDisabled(page == 0);
        if (Widgets::NutPhu(u8"<##field_prev")) --page;
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::Text(u8"Nhóm sân %d / %d", page + 1, pages);
        ImGui::SameLine();
        ImGui::BeginDisabled(page == pages - 1);
        if (Widgets::NutPhu(u8">##field_next")) ++page;
        ImGui::EndDisabled();
        storage->SetInt(pageId, page);
    }
    const size_t firstField = static_cast<size_t>(page) * maxFieldsPerTable;
    const size_t lastField = std::min(firstField + maxFieldsPerTable, danhSachMaSan.size());
    std::vector<TableColumn> cols = {{u8"Khung giờ", 120.0f, ImGuiTableColumnFlags_WidthFixed}};
    for (const auto& slot : danhSachKhungGio)
        cols[0].chieuRong = std::max(cols[0].chieuRong, (ImGui::CalcTextSize(slot.c_str()).x + 12) / TyLeBang());
    const float slotWidth = std::max(150.0f, (ImGui::CalcTextSize(u8"Ngừng hoạt động").x + 24) / TyLeBang());
    for (size_t i = firstField; i < lastField; ++i)
        cols.push_back({danhSachMaSan[i], slotWidth, ImGuiTableColumnFlags_WidthStretch});
    const float rowHeight = ChieuCaoHangBang();
    const float buttonHeight = std::max(30.0f, ImGui::GetFrameHeight());
    const bool scrollY = rowHeight * (danhSachKhungGio.size() + 1) > 440.0f;
    const float height = std::min(440.0f, rowHeight * (danhSachKhungGio.size() + 1) +
                                 ImGui::GetStyle().ScrollbarSize + 8.0f);
    ImGui::PushID(page);
    if (BeginDataTable("##slot_table", cols, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg, height, scrollY)) {
        // Từng hàng là 1 khung giờ
        for (size_t rowIdx = 0; rowIdx < danhSachKhungGio.size(); ++rowIdx) {
            const auto& khungGio = danhSachKhungGio[rowIdx];
            ImGui::TableNextRow(ImGuiTableRowFlags_None, rowHeight);

            // Cột khung giờ
            if (ImGui::TableSetColumnIndex(0)) {
                ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::DarkText);
                TextCell(khungGio.c_str());
                ImGui::PopStyleColor();
            }

            // Các cột sân bóng
            for (size_t colIdx = firstField; colIdx < lastField; ++colIdx) {
                const auto& maSan = danhSachMaSan[colIdx];
                if (!ImGui::TableSetColumnIndex(static_cast<int>(colIdx - firstField + 1))) continue;

                auto key = std::make_pair(maSan, khungGio);
                SlotInfo info;
                auto it = maTranSlot.find(key);
                if (it != maTranSlot.end()) {
                    info = it->second;
                } else {
                    info.status = SlotStatus::Unknown;
                    info.ghiChu = u8"Không có dữ liệu cho khung giờ này.";
                }

                bool isSelected = (choPhepChon && maSan == maSanDangChon && khungGio == khungGioDangChon);
                SlotStatus hienThiStatus = isSelected ? SlotStatus::DangChon : info.status;

                // Xác định màu sắc theo trạng thái ô
                ImVec4 bgCol, borderCol, textCol;
                const char* statusLabel = "";

                switch (hienThiStatus) {
                    case SlotStatus::DangChon:
                        bgCol = ImVec4(1.0f, 0.96f, 0.85f, 1.0f);
                        borderCol = GUI::Theme::Colors::GoldAccent;
                        textCol = ImVec4(0.78f, 0.45f, 0.05f, 1.0f);
                        statusLabel = u8"Đang chọn";
                        break;
                    case SlotStatus::DaDat:
                        bgCol = ImVec4(0.86f, 0.92f, 0.99f, 1.0f);
                        borderCol = GUI::Theme::Colors::Info;
                        textCol = GUI::Theme::Colors::Info;
                        statusLabel = u8"Đã đặt";
                        break;
                    case SlotStatus::BaoTri:
                        bgCol = ImVec4(0.99f, 0.94f, 0.80f, 1.0f);
                        borderCol = GUI::Theme::Colors::Warning;
                        textCol = GUI::Theme::Colors::Warning;
                        statusLabel = u8"Bảo trì";
                        break;
                    case SlotStatus::DaQua:
                        bgCol = ImVec4(0.91f, 0.92f, 0.93f, 1.0f);
                        borderCol = GUI::Theme::Colors::Gray;
                        textCol = GUI::Theme::Colors::Gray;
                        statusLabel = u8"Đã qua";
                        break;
                    case SlotStatus::GiaiDau:
                        bgCol = ImVec4(0.93f, 0.89f, 0.98f, 1.0f);
                        borderCol = ImVec4(0.43f, 0.25f, 0.65f, 1.0f);
                        textCol = borderCol;
                        statusLabel = u8"Giải đấu";
                        break;
                    case SlotStatus::ChoHoanThanh:
                        bgCol=ImVec4(1,.9f,.75f,1);borderCol=GUI::Theme::Colors::Warning;textCol=borderCol;statusLabel=u8"Chờ hoàn thành";break;
                    case SlotStatus::HoanThanh:
                        bgCol=ImVec4(.85f,.94f,.86f,1);borderCol=GUI::Theme::Colors::Primary;textCol=borderCol;statusLabel=u8"Hoàn thành";break;
                    case SlotStatus::DangSuDung:
                        bgCol=ImVec4(.87f,.9f,1,1);borderCol=GUI::Theme::Colors::Info;textCol=borderCol;statusLabel=u8"Đang sử dụng";break;
                    case SlotStatus::KhongDen:
                        bgCol=ImVec4(.96f,.86f,.86f,1);borderCol=GUI::Theme::Colors::Danger;textCol=borderCol;statusLabel=u8"Không đến";break;
                    case SlotStatus::NgungHoatDong:
                        bgCol=GUI::Theme::Colors::GrayHover;borderCol=GUI::Theme::Colors::Gray;textCol=borderCol;statusLabel=u8"Ngừng hoạt động";break;
                    case SlotStatus::Unknown:
                        bgCol = GUI::Theme::Colors::GrayHover;
                        borderCol = GUI::Theme::Colors::Border;
                        textCol = GUI::Theme::Colors::TextSecondary;
                        statusLabel = u8"Chưa rõ";
                        break;
                    case SlotStatus::Trong:
                    default:
                        bgCol = ImVec4(0.88f, 0.96f, 0.91f, 1.0f);
                        borderCol = GUI::Theme::Colors::GrassGreen;
                        textCol = GUI::Theme::Colors::GrassGreen;
                        statusLabel = u8"Trống";
                        break;
                }

                // Vẽ ô nút trạng thái
                std::string btnId = "##slot_" + maSan + "_" + std::to_string(rowIdx);
                ImGui::PushStyleColor(ImGuiCol_Button, bgCol);
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(bgCol.x * 0.95f, bgCol.y * 0.95f, bgCol.z * 0.95f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, bgCol);
                ImGui::PushStyleColor(ImGuiCol_Text, textCol);
                ImGui::PushStyleColor(ImGuiCol_Border, borderCol);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);

                const bool actionable = choPhepChon && ((!allowBookedAction && info.status == SlotStatus::Trong) ||
                    (allowBookedAction && info.status == SlotStatus::ChoHoanThanh && !info.ghiChu.empty()));
                CanGiuaHang(buttonHeight);
                ImGui::PushStyleVar(ImGuiStyleVar_DisabledAlpha, 1.0f);
                ImGui::BeginDisabled(!actionable);
                if (ImGui::Button((std::string(statusLabel) + btnId).c_str(), ImVec2(-1.0f, buttonHeight))) {
                    if (actionable) {
                        if (onSlotClicked) {
                            onSlotClicked(maSan, khungGio);
                        }
                        coThayDoi = true;
                    }
                }

                ImGui::EndDisabled();
                ImGui::PopStyleVar(3);
                ImGui::PopStyleColor(5);

                // Tooltip hiển thị thông tin chi tiết khi rê chuột (hover)
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
                    ImGui::BeginTooltip();
                    ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::DarkText);
                    ImGui::Text(u8"Sân: %s  |  Khung giờ: %s", maSan.c_str(), khungGio.c_str());
                    ImGui::Separator();
                    ImGui::TextWrapped(u8"Trạng thái: %s",statusLabel);
                    if (!info.ghiChu.empty() && info.status!=SlotStatus::BaoTri) ImGui::TextWrapped(u8"Thông tin: %s", info.ghiChu.c_str());
                    if (info.status == SlotStatus::DaDat) {
                        ImGui::Text(u8"Trạng thái: Đã đặt chỗ");
                        if (actionable) ImGui::TextWrapped(u8"Bấm để xác nhận hoàn thành ca.");
                        if (!info.tenKhachHang.empty()) {
                            ImGui::TextWrapped(u8"Khách hàng: %s", info.tenKhachHang.c_str());
                        }
                        if (!info.sdt.empty()) {
                            ImGui::Text(u8"Số ĐT: %s", info.sdt.c_str());
                        }
                        if (info.giaTien > 0) {
                            ImGui::Text(u8"Giá tiền: %lld VNĐ", info.giaTien);
                        }
                    } else if (info.status == SlotStatus::BaoTri) {
                        ImGui::Text(u8"Trạng thái: Sân đang tạm khóa để bảo trì kỹ thuật");
                        if (!info.ghiChu.empty()) {
                            ImGui::TextWrapped(u8"Lý do: %s", info.ghiChu.c_str());
                        }
                    } else if (info.status == SlotStatus::GiaiDau) {
                        ImGui::TextWrapped(u8"Giải đấu: %s", info.tenKhachHang.c_str());
                        ImGui::TextWrapped(u8"Mã giải: %s", info.ghiChu.c_str());
                    } else if (info.status == SlotStatus::Unknown) {
                        ImGui::TextWrapped(u8"Không có dữ liệu xác nhận khả dụng.");
                    } else if (info.status == SlotStatus::DaQua) {
                        ImGui::TextUnformatted(
                            u8"Trạng thái: Khung giờ đã qua, không thể đặt."
                        );
                    } else {
                        ImGui::Text(u8"Trạng thái: Còn trống - Sẵn sàng phục vụ");
                        if (info.giaTien > 0) {
                            ImGui::Text(u8"Đơn giá niêm yết: %lld VNĐ", info.giaTien);
                        }
                        if (actionable) {
                            ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::GrassGreen);
                            ImGui::TextUnformatted(u8"Bấm chuột để chọn đặt khung giờ này");
                            ImGui::PopStyleColor();
                        }
                    }
                    ImGui::PopStyleColor();
                    ImGui::EndTooltip();
                }
            }
        }

        ImGui::EndTable();
    }

    ImGui::PopID(); // Nhóm sân
    ImGui::PopID();
    return coThayDoi;
}

}  // namespace Widgets
