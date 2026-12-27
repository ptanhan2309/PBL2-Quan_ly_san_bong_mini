#include "GUI/Screens/Owner/KhachHangScreen.h"

#include <cstdio>
#include <string>
#include <imgui.h>

#include "GUI/Theme/Theme.h"
#include "GUI/Theme/Fonts.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/StarRating.h"

namespace GUI::Screens::Owner {

void KhachHangScreen::renderPanelChiTietKhachHang() {
    Widgets::Card("card_cust_detail_panel", nullptr, [this]() {
        ImGui::AlignTextToFramePadding();
        if (GUI::Theme::getFonts().title) ImGui::PushFont(GUI::Theme::getFonts().title);
        ImGui::TextWrapped(u8"Chi tiết hồ sơ khách hàng");
        if (GUI::Theme::getFonts().title) ImGui::PopFont();
        ImGui::SameLine();
        ImGui::SetCursorPosX(
            ImGui::GetCursorPosX() 
            + ImGui::GetContentRegionAvail().x - 36.0f
        );
        if (Widgets::NutPhu("X##close_panel", ImVec2(36, 30))) {
            sdtDangChon_.clear();
            tableStateDanhBa_.idDangChon.clear();
            return;
        }
        ImGui::Separator();
        if (GUI::Theme::getFonts().heading) ImGui::PushFont(GUI::Theme::getFonts().heading);
        ImGui::TextWrapped("%s", khachDangChon_.hoTen.c_str());
        if (GUI::Theme::getFonts().heading) ImGui::PopFont();
        ImGui::TextWrapped(u8"SĐT: %s", khachDangChon_.sdt.c_str());
        const int tong = khachDangChon_.soLanDat + khachDangChon_.soLanHuy;
        const float rate = tong ? 100.0f * khachDangChon_.soLanHuy / tong : 0.0f;
        const auto dat = [this]() {
            Widgets::Card("dat", nullptr, 10, 8, [this]() {
                ImGui::TextWrapped(u8"Đã đặt thành công");
                ImGui::TextColored(GUI::Theme::Colors::Primary, u8"%d lần", khachDangChon_.soLanDat);
            });
        };
        const auto huy = [this, rate]() {
            Widgets::Card("huy", nullptr, 10, 8, [this, rate]() {
                ImGui::TextWrapped(u8"Đã hủy lịch");
                ImGui::TextColored(GUI::Theme::Colors::Danger, u8"%d lần (%.0f%%)", khachDangChon_.soLanHuy, rate);
            });
        };
        Widgets::HaiCot("customer_metrics", 150, 150, ImGui::GetContentRegionAvail().x * 0.5f - 8, dat, huy);
        ImGui::Separator();
        // 3. Lịch sử đặt sân gần đây của khách
        ImGui::TextUnformatted(u8"Lịch sử đặt sân gần nhất:");
        ImGui::Spacing();

        if (lichSuDatCuaKhach_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
            ImGui::TextUnformatted(u8"Chưa có đơn đặt sân nào gần đây.");
            ImGui::PopStyleColor();
        } else {
            for (const auto& don : lichSuDatCuaKhach_) {
                ImGui::Bullet(); ImGui::TextWrapped(u8"%s | %s | Sân %s | %s", don.ngay.c_str(), don.tenCoSo.c_str(), don.maSan.c_str(), don.khungGio.c_str());
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // 4. Đánh giá đã gửi
        ImGui::TextUnformatted(u8"Đánh giá & Nhận xét đã gửi:");
        ImGui::Spacing();

        if (danhGiaCuaKhach_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
            ImGui::TextUnformatted(u8"Khách hàng chưa gửi đánh giá nào.");
            ImGui::PopStyleColor();
        } else {
            for (const auto& dg : danhGiaCuaKhach_) {
                int score = dg.soSao;
                Widgets::StarRating(nullptr, ("panel_star_" + dg.id).c_str(), score, true, 16.0f);
                ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::DarkText);
                ImGui::TextWrapped(u8"\"%s\" (Sân %s)", dg.noiDung.c_str(), dg.maSan.c_str());
                ImGui::PopStyleColor();
                ImGui::Spacing();
            }
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

    });
}

}  // namespace GUI::Screens::Owner
