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
            if(!giaChoLuu_.empty()){Widgets::ToastLoi(u8"Hãy lưu hoặc bỏ bản nháp bảng giá trước.");}
            else {
            auto kq = GUI::App::Facade::getInstance().sinhKhungGioTuDong(gioMoCua_, gioDongCua_, cho60_ && cho90_ ? 0 : (cho60_ ? 60 : (cho90_ ? 90 : -1)));
            if (kq.ok) {
                reloadViewModel();
            } else if (!kq.loi.empty()) {
                Widgets::ToastLoi(kq.loi);
            }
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

        const std::vector<Widgets::TableColumn> cols = {
            {u8"Mã KG", 80, ImGuiTableColumnFlags_WidthFixed},
            {u8"Giờ bắt đầu", 120, ImGuiTableColumnFlags_WidthFixed},
            {u8"Giờ kết thúc", 120, ImGuiTableColumnFlags_WidthFixed},
            {u8"Đặc tính", 140, ImGuiTableColumnFlags_WidthStretch}};
        if (Widgets::BeginDataTable("##tbl_khung_gio", cols,
                ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg, 400.0f)) {
            for (const auto& kg : danhSachKhungGio_) {
                ImGui::TableNextRow(ImGuiTableRowFlags_None, Widgets::ChieuCaoHangBang());

                if (ImGui::TableSetColumnIndex(0))
                    Widgets::TextCell(kg.id.c_str());

                if (ImGui::TableSetColumnIndex(1))
                    Widgets::TextCell(kg.batDau.c_str());

                if (ImGui::TableSetColumnIndex(2))
                    Widgets::TextCell(kg.ketThuc.c_str());

                if (!ImGui::TableSetColumnIndex(3)) continue;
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

bool FieldManagementScreen::savePendingPrices(){
    if(giaChoLuu_.empty())return true;
    LinkedList<VenuePriceRecord> changes;
    for(const auto& item:giaChoLuu_){
        const auto& slot=item.first.first;
        VenuePriceRecord p; p.fieldSize=item.first.second;p.startTime=slot.substr(0,5);
        p.durationMinutes=viewDuration_;p.priceVnd=item.second;changes.push_back(p);
    }
    auto result=GUI::App::Facade::getInstance().savePriceBatch(changes);
    if(!result.ok){loiGiaThue_=result.loi;Widgets::ToastLoi(result.loi);return false;}
    giaChoLuu_.clear();loiGiaThue_.clear();
    Widgets::ToastThanhCong(u8"Đã lưu toàn bộ bảng giá.");
    return true;
}
void FieldManagementScreen::requestLeave(std::function<void()> action){
    if(giaChoLuu_.empty()){action();return;}
    pendingNavigation_=std::move(action);
}
void FieldManagementScreen::renderPendingNavigation(){
    if(!pendingNavigation_)return;
    if(!ImGui::IsPopupOpen(u8"Bảng giá chưa lưu"))ImGui::OpenPopup(u8"Bảng giá chưa lưu");
    if(Widgets::BeginModal(u8"Bảng giá chưa lưu",480)){
        ImGui::TextWrapped(u8"Bạn có %zu ô giá chưa lưu. Chọn cách xử lý trước khi chuyển màn hình.",giaChoLuu_.size());
        bool leave=false;
        if(Widgets::NutChinh(u8"Lưu"))leave=savePendingPrices();
        Widgets::CungHangNeuVua(130);
        if(Widgets::NutNguyHiem(u8"Bỏ thay đổi")){giaChoLuu_.clear();leave=true;}
        Widgets::CungHangNeuVua(100);
        if(Widgets::NutPhu(u8"Quay lại")){pendingNavigation_={};ImGui::CloseCurrentPopup();}
        if(leave){auto action=std::move(pendingNavigation_);pendingNavigation_={};ImGui::CloseCurrentPopup();action();}
        Widgets::EndModal();
    }
}
void FieldManagementScreen::renderTabGiaThueMaTran(){
    Widgets::Card("card_tab_pricing_matrix",u8"Bảng giá thuê sân",[this](){
        std::vector<int> types;
        for(int size:{5,7,11})if(std::any_of(danhSachSan_.begin(),danhSachSan_.end(),[&](const auto& f){return f.loaiSan==size;}))types.push_back(size);
        if(types.empty()||danhSachKhungGio_.empty()){ImGui::TextDisabled(u8"Chưa có loại sân hoặc ca hoạt động.");return;}
        const int n=static_cast<int>(danhSachKhungGio_.size());
        bulkType_=std::clamp(bulkType_,0,static_cast<int>(types.size())-1);
        bulkStart_=std::clamp(bulkStart_,0,n-1);bulkEnd_=std::clamp(bulkEnd_,bulkStart_,n-1);
        ImGui::TextWrapped(u8"Giá cho ca %d phút · thay đổi sẽ được lưu đồng thời.",viewDuration_);
        if(ImGui::CollapsingHeader(u8"Áp dụng giá hàng loạt")){
            std::vector<std::string> names,slots;
            for(int size:types)names.push_back(std::to_string(size)+u8" người");
            for(const auto& kg:danhSachKhungGio_)slots.push_back(kg.batDau+" - "+kg.ketThuc);
            Widgets::Combo(u8"Loại sân","##bulk_type",bulkType_,names);
            Widgets::Combo(u8"Từ ca","##bulk_from",bulkStart_,slots);
            Widgets::Combo(u8"Đến ca","##bulk_to",bulkEnd_,slots);
            Widgets::InputInt(u8"Giá mỗi ca (VNĐ)","##bulk_price",bulkPrice_,nullptr,10000,50000);
            if(bulkEnd_>=bulkStart_ && bulkPrice_>0 && bulkPrice_<=100000000){
                ImGui::TextWrapped(u8"Xem trước: %d ca, sân %d người, %d phút.",bulkEnd_-bulkStart_+1,types[bulkType_],viewDuration_);
                if(Widgets::NutPhu(u8"Áp dụng vào bản nháp")){
                    for(int i=bulkStart_;i<=bulkEnd_;++i)giaChoLuu_[{slots[i],types[bulkType_]}]=bulkPrice_;
                }
            }
        }
        auto& facade=GUI::App::Facade::getInstance();
        std::vector<Widgets::TableColumn> priceCols = {
            {u8"Khung giờ", 155, ImGuiTableColumnFlags_WidthFixed}};
        for (int size : types)
            priceCols.push_back({std::to_string(size) + u8" người (VNĐ)", 204, ImGuiTableColumnFlags_WidthStretch});
        if (Widgets::BeginDataTable("##pricing", priceCols,
                ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg,
                std::min(450.0f, 44.0f * (n + 1) + ImGui::GetStyle().ScrollbarSize + 8.0f), true)) {
            for(int i=0;i<n;++i){
                const auto& kg=danhSachKhungGio_[i];auto slot=kg.batDau+" - "+kg.ketThuc;
                ImGui::TableNextRow(ImGuiTableRowFlags_None,Widgets::ChieuCaoHangBang());
                if (ImGui::TableSetColumnIndex(0)) Widgets::TextCell(slot.c_str());
                for(size_t c=0;c<types.size();++c){
                    if (!ImGui::TableSetColumnIndex(static_cast<int>(c+1))) continue;
                    auto key=std::make_pair(slot,types[c]);
                    auto it=giaChoLuu_.find(key);int value=it!=giaChoLuu_.end()?it->second:static_cast<int>(facade.getGiaMaTran(slot,types[c]));
                    ImGui::PushID(i);ImGui::PushID(types[c]);Widgets::CanGiuaHang(ImGui::GetFrameHeight());
                    const float inputWidth = Widgets::RongVua(204.0f * Widgets::TyLeBang());
                    Widgets::CanGiuaCot(inputWidth);
                    if(Widgets::InputInt(nullptr,"##price",value,nullptr,10000,50000,inputWidth))giaChoLuu_[key]=value;
                    ImGui::PopID();ImGui::PopID();
                }
            }
            ImGui::EndTable();
        }
        ImGui::TextWrapped(u8"%zu ô chưa lưu.",giaChoLuu_.size());
        if(!loiGiaThue_.empty())ImGui::TextWrapped("%s",loiGiaThue_.c_str());
        if(Widgets::NutChinh(u8"Lưu toàn bộ"))savePendingPrices();
        Widgets::CungHangNeuVua(125);
        if(Widgets::NutPhu(u8"Bỏ thay đổi"))giaChoLuu_.clear();
    });
}

void FieldManagementScreen::renderTabTinhTrangTheoNgay() {
    Widgets::Card("card_tab_slot_grid", u8"Tình trạng theo ngày", [this]() {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
        ImGui::TextWrapped(u8"Xem tình trạng theo ngày. Xử lý từng đơn tại mục Đơn đặt sân để không nhầm các ca chồng lên lưới.");
        ImGui::PopStyleColor();
        ImGui::Spacing();

        // Render widget dùng chung SlotGrid
        bool coDoiNgay = Widgets::SlotGrid::Render(
            "owner_slot_grid",
            ngayXemSlot_,
            dsMaSanSlot_,
            dsKhungGioSlot_,
            maTranSlot_,
            false,
            "", "", nullptr, false
        );

        if (coDoiNgay) {
            reloadViewModel();
        }
    });

}

}  // namespace GUI::Screens::Owner
