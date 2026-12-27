#include "GUI/Screens/Owner/FieldManagementScreen.h"

#include <algorithm>
#include <cstdio>
#include <imgui.h>

#include "Core/DateTime.h"
#include "GUI/Theme/Theme.h"
#include "GUI/App/Session.h"
#include "GUI/Widgets/Badge.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/ComboRadio.h"
#include "GUI/Widgets/InputFields.h"
#include "GUI/Widgets/Modal.h"
#include "GUI/Widgets/TimePicker.h"
#include "GUI/Widgets/Toast.h"

namespace GUI::Screens::Owner {

void FieldManagementScreen::renderTabKhungGio() {
    Widgets::Card("card_tab_timeslot", u8"Thiết lập khung giờ hoạt động của cơ sở", [this]() {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
        ImGui::TextWrapped(u8"Chọn giờ mở/đóng cửa và bước thời lượng để tự động tính toán và sinh toàn bộ các khung giờ phục vụ trong ngày.");
        ImGui::PopStyleColor();
        ImGui::Spacing();


        if (ImGui::BeginTable(
                "##operating_hours_layout",
                2,
                ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoBordersInBody
            )) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            Widgets::TimePicker(u8"Giờ mở cửa:", "tp_open_time", gioMoCua_);
            ImGui::TableSetColumnIndex(1);
            Widgets::TimePicker(u8"Giờ đóng cửa:", "tp_close_time", gioDongCua_);

            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Checkbox(u8"Ca 60 phút", &cho60_);
            ImGui::Checkbox(u8"Ca 90 phút", &cho90_);
            ImGui::TableSetColumnIndex(1);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImGui::GetTextLineHeightWithSpacing());
            if (Widgets::NutChinh(u8"Sinh khung giờ tự động", ImVec2(220.0f, 36.0f))) {
            auto kq = GUI::App::Facade::getInstance().sinhKhungGioTuDong(gioMoCua_, gioDongCua_, cho60_ && cho90_ ? 0 : (cho60_ ? 60 : (cho90_ ? 90 : -1)));
            if (kq.ok) {
                reloadViewModel();
            } else if (!kq.loi.empty()) {
                Widgets::ToastLoi(kq.loi);
            }
            }
            ImGui::EndTable();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // 3. Danh sách khung giờ hiện tại
        ImGui::TextUnformatted(u8"Danh sách khung giờ đang áp dụng:");
        ImGui::Spacing();

        if (ImGui::BeginTable("##tbl_khung_gio", 4, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn(u8"Mã KG", ImGuiTableColumnFlags_WidthFixed, 80.0f);
            ImGui::TableSetupColumn(u8"Giờ bắt đầu", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn(u8"Giờ kết thúc", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn(u8"Đặc tính", ImGuiTableColumnFlags_WidthFixed, 140.0f);
            ImGui::TableHeadersRow();

            for (const auto& kg : danhSachKhungGio_) {
                ImGui::TableNextRow(ImGuiTableRowFlags_None, 44);

                ImGui::TableSetColumnIndex(0);
                Widgets::TextCell(kg.id.c_str());

                ImGui::TableSetColumnIndex(1);
                Widgets::TextCell(kg.batDau.c_str());

                ImGui::TableSetColumnIndex(2);
                Widgets::TextCell(kg.ketThuc.c_str());

                ImGui::TableSetColumnIndex(3);
                Widgets::CanGiuaHang(24);
                if (kg.laGioVang) {
                    Widgets::BadgeNoiBat(u8"Giờ vàng");
                } else {
                    Widgets::Badge(u8"Giờ thường", GUI::Theme::Colors::GrayHover, GUI::Theme::Colors::DarkText);
                }
            }

            ImGui::EndTable();
        }
    });
}

void FieldManagementScreen::renderTabGiaThueMaTran() {
    Widgets::Card("card_tab_pricing_matrix", u8"Bảng giá thuê sân", [this]() {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
        ImGui::TextWrapped(u8"Cấu hình biểu giá thuê trực tiếp tại từng ô. Các khung giờ vàng được tô nền vàng nhạt để dễ phân biệt.");
        ImGui::PopStyleColor();
        ImGui::Spacing();

        // Checkbox áp dụng cho tất cả sân cùng loại
        ImGui::Checkbox(u8"Áp dụng mức giá thay đổi cho TẤT CẢ khung giờ của cùng loại sân", &apDungTatCaCungLoai_);
        ImGui::Spacing();
        ImGui::Spacing();

        auto& facade = GUI::App::Facade::getInstance();
        ImGuiTableFlags flags = ImGuiTableFlags_BordersInnerH |
                                ImGuiTableFlags_RowBg |
                                ImGuiTableFlags_SizingStretchSame;

        const float priceCol = std::max(178.0f, 100.0f + 2 * ImGui::GetFrameHeight());
        const float minWidth = 150 + 3 * priceCol + 8 * ImGui::GetStyle().CellPadding.x;
        const bool scroll = ImGui::GetContentRegionAvail().x < minWidth;
        if (scroll) {
            flags |= ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY;
            ImGui::TextDisabled(u8"Cuộn ngang để xem đủ bảng giá.");
        }
        if (ImGui::BeginTable("##tbl_pricing_matrix", 4, flags,
                ImVec2(0, scroll ? std::min(460.0f, 48.0f * (danhSachKhungGio_.size() + 1)) : 0),
                scroll ? minWidth : 0)) {
            ImGui::TableSetupColumn(u8"Khung giờ", ImGuiTableColumnFlags_WidthFixed, 150.0f);
            const auto priceFlag = scroll ? ImGuiTableColumnFlags_WidthFixed : ImGuiTableColumnFlags_WidthStretch;
            ImGui::TableSetupColumn(u8"Sân 5 người (VNĐ)", priceFlag, scroll ? priceCol : 1);
            ImGui::TableSetupColumn(u8"Sân 7 người (VNĐ)", priceFlag, scroll ? priceCol : 1);
            ImGui::TableSetupColumn(u8"Sân 11 người (VNĐ)", priceFlag, scroll ? priceCol : 1);
            if (scroll) ImGui::TableSetupScrollFreeze(1, 1);
            ImGui::TableHeadersRow();

            for (size_t r = 0; r < danhSachKhungGio_.size(); ++r) {
                const auto& kg = danhSachKhungGio_[r];
                std::string kgStr = kg.batDau + " - " + kg.ketThuc;

                ImGui::TableNextRow(ImGuiTableRowFlags_None, 44);

                // Cột Khung giờ
                ImGui::TableSetColumnIndex(0);
                if (kg.laGioVang) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.78f, 0.45f, 0.05f, 1.0f));
                    Widgets::TextCell((kgStr + u8" [Vàng]").c_str());
                    ImGui::PopStyleColor();
                } else {
                    Widgets::TextCell(kgStr.c_str());
                }

                // Cột giá sân 5, 7, 11
                int loaiSans[] = {5, 7, 11};
                for (int c = 0; c < 3; ++c) {
                    ImGui::TableSetColumnIndex(c + 1);

                    int loai = loaiSans[c];
                    int giaHienTai = facade.getGiaMaTran(kgStr, loai);
                    const auto priceKey = std::make_pair(kgStr, loai);
                    auto pending = giaChoLuu_.find(priceKey);
                    int giaTam = pending == giaChoLuu_.end()
                        ? giaHienTai
                        : pending->second;

                    std::string inputId = "##gia_" + std::to_string(r) + "_" + std::to_string(loai);

                    if (kg.laGioVang) {
                        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(1.0f, 0.96f, 0.85f, 1.0f));
                    }

                    Widgets::CanGiuaHang(ImGui::GetFrameHeight());
                    if (Widgets::InputInt(nullptr, inputId.c_str(), giaTam, nullptr, 10000, 50000)) {
                        if (giaTam >= 50000) {
                            giaChoLuu_[priceKey] = giaTam;
                        }
                    }

                    if (kg.laGioVang) {
                        ImGui::PopStyleColor();
                    }
                }
            }

            ImGui::EndTable();
        }

        ImGui::Spacing();
        if (!loiGiaThue_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::RedDanger);
            ImGui::TextWrapped("%s", loiGiaThue_.c_str());
            ImGui::PopStyleColor();
        }
        if (Widgets::NutChinh(u8"Lưu cấu hình biểu giá", ImVec2(200.0f, 36.0f))) {
            loiGiaThue_.clear();
            std::map<int, int> allTypePrices;
            for (const auto& pending : giaChoLuu_) {
                const bool applyAll = apDungTatCaCungLoai_;
                if (applyAll && allTypePrices.find(pending.first.second) != allTypePrices.end()) {
                    continue;
                }
                auto result = facade.capNhatGiaMaTran(
                    pending.first.first, pending.first.second,
                    pending.second, applyAll
                );
                if (!result.ok) {
                    loiGiaThue_ = result.loi;
                    break;
                }
                if (applyAll) {
                    allTypePrices[pending.first.second] = pending.second;
                }
            }
            if (loiGiaThue_.empty()) {
                reloadViewModel();
                Widgets::ToastThanhCong(u8"Đã lưu bảng giá của cơ sở.");
            }
        }
    });
}

void FieldManagementScreen::renderTabTinhTrangTheoNgay() {
    Widgets::Card("card_tab_slot_grid", u8"Tình trạng theo ngày", [this]() {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
        ImGui::TextWrapped(u8"Xem trực quan tình trạng Trống / Đã đặt / Bảo trì của mọi sân bóng trong cụm theo từng khung giờ trong ngày.");
        ImGui::PopStyleColor();
        ImGui::Spacing();

        // Render widget dùng chung SlotGrid
        bool coDoiNgay = Widgets::SlotGrid::Render(
            "owner_slot_grid",
            ngayXemSlot_,
            dsMaSanSlot_,
            dsKhungGioSlot_,
            maTranSlot_,
            true,
            "",
            "",
            [this](const std::string& maSan, const std::string& khungGio) {
                const auto slot = maTranSlot_.find({maSan, khungGio});
                if (slot == maTranSlot_.end()) return;
                if (slot->second.status == Widgets::SlotStatus::DaDat && !slot->second.ghiChu.empty()) {
                    bookingToComplete_ = slot->second.ghiChu;
                    Widgets::MoModalXacNhan(u8"Xác nhận hoàn thành ca");
                }
            }, true
        );

        if (coDoiNgay) {
            reloadViewModel();
        }
    });
    const std::string message = u8"Xác nhận ca đã kết thúc và khách đã sử dụng sân? Mã đơn: " + bookingToComplete_;
    Widgets::ModalXacNhan(u8"Xác nhận hoàn thành ca", message.c_str(), [this]() {
        const auto result = GUI::App::Facade::getInstance().xacNhanDaHoanThanhDon(bookingToComplete_);
        if (result.ok) { reloadViewModel(); Widgets::ToastThanhCong(u8"Đã hoàn thành ca."); }
        else Widgets::ToastLoi(result.loi);
    }, u8"Hoàn thành", u8"Quay lại");
}

}  // namespace GUI::Screens::Owner
