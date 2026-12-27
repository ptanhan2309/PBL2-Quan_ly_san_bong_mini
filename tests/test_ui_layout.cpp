#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <imgui.h>
#include <imgui_internal.h>
#include "GUI/Theme/Theme.h"
#include "GUI/Theme/Fonts.h"
#include "GUI/Widgets/Badge.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/Calendar.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/DatePicker.h"
#include "GUI/Widgets/InputFields.h"
#include "GUI/Widgets/Modal.h"
#include "GUI/Widgets/SlotGrid.h"
#include "GUI/Widgets/StarRating.h"
#include "GUI/Widgets/Table.h"
#include "GUI/Widgets/TimePicker.h"

namespace {
void testLockedTables() {
    auto& io = ImGui::GetIO();
    const std::vector<Widgets::TableColumn> cols = {
        {u8"Mã đơn", 100, ImGuiTableColumnFlags_WidthFixed},
        {u8"Sân bóng", 170, ImGuiTableColumnFlags_WidthStretch, 0.5f, true},
        {u8"Ngày đá", 110, ImGuiTableColumnFlags_WidthFixed},
        {u8"Khung giờ", 140, ImGuiTableColumnFlags_WidthFixed},
        {u8"Giá tiền", 120, ImGuiTableColumnFlags_WidthFixed},
        {u8"Trạng thái", 140, ImGuiTableColumnFlags_WidthFixed},
        {u8"Hành động", 124, ImGuiTableColumnFlags_WidthFixed}};
    // LÝ DO CHỌN: Kiểm tra vùng hình học thật trong ImGui, không chỉ kiểm tra không crash.
    for (float fontScale : {1.0f, 1.5f, 2.0f}) {
        io.FontGlobalScale = fontScale;
        for (float windowWidth : {1500.0f, 850.0f, 600.0f, 1500.0f}) {
            for (int frame = 0; frame < 5; ++frame) {
                io.DisplaySize = ImVec2(windowWidth, 700);
                io.DeltaTime = 1.0f / 60;
                ImGui::NewFrame();
                ImGui::SetNextWindowPos(ImVec2(0, 0));
                ImGui::SetNextWindowSize(ImVec2(windowWidth, 700));
                ImGui::Begin("table_geometry", nullptr, ImGuiWindowFlags_NoDecoration);
                assert(Widgets::BeginDataTable("booking", cols,
                    ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Sortable |
                    ImGuiTableFlags_Resizable | ImGuiTableFlags_Reorderable | ImGuiTableFlags_Hideable,
                    220.0f, true));
                auto* t = ImGui::GetCurrentTable();
                assert(!(t->Flags & (ImGuiTableFlags_Resizable | ImGuiTableFlags_Reorderable | ImGuiTableFlags_Hideable)));
                for (int c = 0; c < t->ColumnsCount; ++c) {
                    assert(t->Columns[c].Flags & ImGuiTableColumnFlags_NoResize);
                    assert(t->Columns[c].WidthGiven >= cols[c].chieuRong * fontScale - 2.0f);
                }
                assert(ImGui::TableGetSortSpecs() != nullptr);
                ImGui::TableNextRow(ImGuiTableRowFlags_None, 70.0f);
                if (ImGui::TableSetColumnIndex(5)) {
                    const float cx = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x * 0.5f;
                    Widgets::BookingStatusBadge(u8"Chờ hoàn thành");
                    assert(std::fabs((ImGui::GetItemRectMin().x + ImGui::GetItemRectMax().x) * .5f - cx) <= 1.5f);
                    const float cy = t->RowPosY1 + t->RowMinHeight * 0.5f;
                    assert(std::fabs((ImGui::GetItemRectMin().y + ImGui::GetItemRectMax().y) * .5f - cy) <= 1.5f);
                }
                if (ImGui::TableSetColumnIndex(6)) {
                    const float cx = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x * .5f;
                    Widgets::CanGiuaHang(24);
                    Widgets::CanGiuaCot(80);
                    ImGui::Button(u8"Hủy đơn", ImVec2(80, 24));
                    assert(std::fabs((ImGui::GetItemRectMin().x + ImGui::GetItemRectMax().x) * .5f - cx) <= 1.5f);
                }
                for (int r = 0; r < 7; ++r) {
                    ImGui::TableNextRow(ImGuiTableRowFlags_None, 44);
                    if (ImGui::TableSetColumnIndex(1))
                        Widgets::TextCell(u8"Cơ sở Sao Vàng / Sân 5 người", .5f, true);
                }
                if (t->Flags & ImGuiTableFlags_ScrollX) {
                    auto* w = t->InnerWindow;
                    if (frame >= 2) {
                        assert(w->ScrollMax.x > 0);
                        if (frame >= 3) {
                            assert(std::fabs(w->Scroll.x - w->ScrollMax.x) <= 1.5f);
                            const auto& last = t->Columns[t->ColumnsCount - 1];
                            assert(last.IsVisibleX && last.WorkMaxX <= t->InnerClipRect.Max.x + 1.5f);
                        }
                    }
                    ImGui::SetScrollX(w, w->ScrollMax.x);
                } else {
                    assert(t->Columns[t->ColumnsCount - 1].WorkMaxX <= t->WorkRect.Max.x + 1.5f);
                }
                ImGui::EndTable();
                ImGui::End();
                ImGui::Render();
            }
        }
    }
    io.FontGlobalScale = 1.0f;
}

void testSlotGridScroll() {
    auto& io = ImGui::GetIO();
    const std::vector<std::string> slots = {"06:00 - 07:30", "07:30 - 09:00", "09:00 - 10:30",
        "10:30 - 12:00", "12:00 - 13:30", "13:30 - 15:00", "15:00 - 16:30",
        "16:30 - 18:00", "18:00 - 19:30", "19:30 - 21:00", "21:00 - 22:30"};
    std::string date = "28/12/2026";
    for (int count : {13, 20, 99, 501}) {
        std::vector<std::string> fields;
        for (int i = 0; i < count; ++i) fields.push_back("S5-" + std::to_string(i + 1));
        const std::map<std::pair<std::string, std::string>, Widgets::SlotInfo> grid;
        for (int frame = 0; frame < 5; ++frame) {
            io.DisplaySize = ImVec2(900, 768);
            io.DeltaTime = 1.0f / 60;
            ImGui::NewFrame();
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImVec2(900, 768));
            ImGui::Begin("slot_geometry", nullptr, ImGuiWindowFlags_NoDecoration);
            ImGui::PushID("grid");
            const int page = count > 500 ? 1 : 0;
            ImGui::GetStateStorage()->SetInt(ImGui::GetID("##field_page"), page);
            ImGui::PushID(page);
            const ImGuiID id = ImGui::GetID("##slot_table");
            ImGui::PopID();
            ImGui::PopID();
            Widgets::SlotGrid::Render("grid", date, fields, slots, grid);
            auto* t = ImGui::GetCurrentContext()->Tables.GetByKey(id);
            assert(t && t->ColumnsCount == (page ? count - 500 : count) + 1);
            auto* w = t->InnerWindow;
            if (count <= 500) {
                assert(t->Flags & ImGuiTableFlags_ScrollX);
                if (frame >= 2) {
                    assert(w->ScrollMax.x > 0);
                    if (frame >= 3) {
                        const auto& last = t->Columns[t->ColumnsCount - 1];
                        assert(std::fabs(w->Scroll.x - w->ScrollMax.x) <= 1.5f);
                        assert(last.IsVisibleX && last.WorkMaxX <= t->InnerClipRect.Max.x + 1.5f);
                        assert(std::string(ImGui::TableGetColumnName(t, t->ColumnsCount - 1)) == fields.back());
                    }
                }
                ImGui::SetScrollX(w, w->ScrollMax.x);
            }
            // Cuộn dọc tới ca cuối cùng, kể cả sau khi cuộn ngang.
            if (frame >= 3) {
                assert(w->ScrollMax.y > 0 && std::fabs(w->Scroll.y - w->ScrollMax.y) <= 1.5f);
                assert(t->RowPosY2 <= t->InnerClipRect.Max.y + 2.0f);
            }
            ImGui::SetScrollY(w, w->ScrollMax.y);
            ImGui::End();
            ImGui::Render();
        }
    }
}
}

int main() {
    ImGui::CreateContext();
    GUI::Theme::apply();
    GUI::Theme::loadFonts();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    unsigned char* pixels; int tw, th;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &tw, &th);

    assert(Widgets::TuKhoaThuong(u8"NGUYỄN ĐẶNG") == u8"nguyễn đặng");
    Widgets::TableState table;
    std::vector<Widgets::TableColumn> cols = {
        {u8"Mã sân", 100, ImGuiTableColumnFlags_WidthFixed},
        {u8"Tên sân", 240, ImGuiTableColumnFlags_WidthStretch},
        {u8"Trạng thái", 150, ImGuiTableColumnFlags_WidthFixed},
        {u8"Hành động", 210, ImGuiTableColumnFlags_WidthFixed}};
    std::vector<Widgets::TableRow> rows;
    for (int i = 0; i < 30; ++i)
        rows.push_back({std::to_string(i), {std::to_string(i), u8"Nguyễn Đặng - tên sân rất dài để kiểm tra xuống hàng và cắt chữ", u8"Chờ xác nhận", ""}, nullptr, {}});
    std::vector<std::string> fields, slots = {"06:00 - 07:30", "07:30 - 09:00", "09:00 - 10:30"};
    for (int i = 0; i < 20; ++i) fields.push_back("S5-" + std::to_string(i));
    const std::map<std::pair<std::string, std::string>, Widgets::SlotInfo> grid = {};
    Widgets::CalendarState calendar;
    std::string date = "28/12/2026", time = "17:30";
    int quantity = 1, stars = 5;
    // LÝ DO CHỌN: Kiểm tra trực tiếp ImGui qua nhiều frame, không cần GPU.
    // Các kích thước mô phỏng vùng chính sau sidebar 224px của ứng dụng.
    for (int f = 0; f < 100; ++f) {
        const float width = f < 25 ? 1920 : f < 50 ? 1141 : f < 75 ? 1024 : 1366;
        io.DisplaySize = ImVec2(width, 768);
        io.DeltaTime = 1.0f / 60;
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(224, 0));
        ImGui::SetNextWindowSize(ImVec2(width - 224, 768));
        ImGui::Begin("root", nullptr, ImGuiWindowFlags_NoDecoration);
        const float x = ImGui::GetCursorScreenPos().x;
        const float outer = ImGui::GetContentRegionAvail().x;
        Widgets::Card("test_card", u8"Danh sách sân", [&] {
            const float leftPad = ImGui::GetCursorScreenPos().x - x;
            const float rightPad = outer - leftPad - ImGui::GetContentRegionAvail().x;
            assert(leftPad >= 15 && std::fabs(leftPad - rightPad) <= 2);
            ImGui::TextWrapped(u8"Kiểm tra chiều rộng card và dữ liệu dài.");
        });
        ImVec2 left{}, right{};
        float leftW = 0, rightW = 0;
        Widgets::HaiCot("test_panel", 540, 360, 400, [&] {
            left = ImGui::GetWindowPos(); leftW = ImGui::GetWindowWidth();
            Widgets::Card("list", u8"Danh bạ", [&] {
                Widgets::Table("table", cols, f % 25 < 5 ? std::vector<Widgets::TableRow>{} : rows, table,
                    [](const Widgets::TableRow& row, int c) {
                        if (c == 2) { Widgets::BookingStatusBadge(row.oDuLieu[2].c_str()); }
                        else if (c == 3) { Widgets::CanGiuaHang(24); ImGui::Button("Edit", ImVec2(60,24)); }
                        else Widgets::TextCell(row.oDuLieu[c].c_str());
                    }, [](const Widgets::TableRow&) {});
            });
        }, [&] {
            right = ImGui::GetWindowPos(); rightW = ImGui::GetWindowWidth();
            Widgets::Card("detail", u8"Chi tiết hồ sơ", [&] {
                ImGui::TextWrapped(u8"Tên khách hàng rất dài, lịch sử đặt sân và nhận xét cần đọc đầy đủ.");
                Widgets::StarRating(nullptr, "stars", stars, true, 18);
            });
        });
        if (outer >= 916) {
            assert(right.x >= left.x + leftW + 14);
            assert(std::fabs(right.y - left.y) <= 2);
            assert(leftW >= 539 && rightW >= 359);
        } else {
            assert(std::fabs(right.x - left.x) <= 2);
            assert(right.y > left.y);
            assert(std::fabs(leftW - rightW) <= 2);
        }
        Widgets::Card("fields", u8"Tình trạng sân", [&] {
            Widgets::SlotGrid::Render("grid", date, fields, slots, grid);
            Widgets::Calendar("calendar", calendar);
        });
        if (f == 0) Widgets::MoModalXacNhan("test_modal");
        if (Widgets::BeginModal("test_modal", 440)) {
            float w = ImGui::GetWindowWidth();
            assert(std::fabs(w - 440.0f) <= 1.0f);
            if (f % 25 > 1) {
                const auto pos = ImGui::GetWindowPos();
                assert(std::fabs(pos.x + w * 0.5f - width * 0.5f) <= 2);
            }
            quantity = f % 2 ? 1 : 99;
            Widgets::InputInt(u8"Số lượng sân", "quantity", quantity);
            Widgets::DatePicker(u8"Ngày", "date", date);
            Widgets::TimePicker(u8"Giờ", "time", time);
            if (f == 99) ImGui::CloseCurrentPopup();
            Widgets::EndModal();
        } else {
            assert(false && "Popup đã mở phải duy trì qua các frame");
        }
        ImGui::End();
        ImGui::Render();
    }
    testLockedTables();
    testSlotGridScroll();
    ImGui::DestroyContext();
    std::cout << "PASS: 100 frames, 4 viewport sizes, card padding, responsive panels, modal size and center, tables, date/time and schedules; locked column widths, centered widgets, scroll to last field.\n";
}
