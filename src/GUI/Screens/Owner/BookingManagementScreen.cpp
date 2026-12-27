#include "GUI/Screens/Owner/BookingManagementScreen.h"
#include "GUI/Widgets/FacilityPicker.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/Badge.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/Modal.h"
#include "GUI/Widgets/DatePicker.h"
#include "GUI/Widgets/InputFields.h"
#include "GUI/Widgets/Toast.h"
#include "GUI/App/ViewFormat.h"
#include "Core/DateTime.h"
#include <algorithm>

namespace GUI::Screens::Owner {
namespace {
const char* statuses[]={"","CONFIRMED","IN_PROGRESS","AWAITING_COMPLETION","COMPLETED","CANCELLED","NO_SHOW","PENDING"};
const char* labels[]={u8"Tất cả",u8"Đã xác nhận",u8"Đang sử dụng",u8"Chờ hoàn thành",u8"Đã hoàn thành",u8"Đã hủy",u8"Không đến",u8"Chờ xác nhận"};
}
void BookingManagementScreen::onEnter(){reload();}
void BookingManagementScreen::reload(){
    auto& f=GUI::App::Facade::getInstance();
    facilities_=f.getCoSoCuaChuSan();bookings_=f.getDonDatCuaChuSan();filter();
}
void BookingManagementScreen::filter(){
    rows_.clear();
    for(const auto& b:bookings_){
        if((!facility_.empty()&&b.facilityId!=facility_)||(!date_.empty()&&DateTime::toIsoDate(date_)!=DateTime::toIsoDate(b.ngay))||
           (status_&&b.trangThai!=statuses[status_]))continue;
        rows_.push_back({b.maDon,{b.maDon,b.tenCoSo+" / "+b.maSan,b.tenKhachHang+" / "+b.sdt,b.ngay,b.khungGio,
            GUI::App::ViewFormat::nhomNghin(b.giaTien),b.trangThai,b.lyDo},nullptr,
            {"","","",DateTime::toIsoDate(b.ngay),"",std::to_string(b.giaTien)}});
    }
    table_.trangHienTai=1;
}
void BookingManagementScreen::render(){
    Widgets::Card("owner_bookings",u8"Quản lý đơn đặt sân",[this](){
        if(Widgets::FacilityPicker("##booking_facility",facilities_,facility_,true))filter();
        if(Widgets::InputText(u8"Ngày sử dụng (để trống: tất cả)","##booking_day",date_,nullptr,"dd/MM/yyyy",230))filter();
        if(ImGui::Combo(u8"Trạng thái",&status_,labels,8))filter();
        if(Widgets::NutPhu(u8"Làm mới"))reload();
        const std::vector<Widgets::TableColumn> cols={
            {u8"Mã đơn",100,ImGuiTableColumnFlags_WidthFixed},{u8"Cơ sở / sân",180,ImGuiTableColumnFlags_WidthStretch,0.5f,true},
            {u8"Khách hàng",180,ImGuiTableColumnFlags_WidthStretch,0.5f,true},{u8"Ngày",100,ImGuiTableColumnFlags_WidthFixed},
            {u8"Ca",125,ImGuiTableColumnFlags_WidthFixed},{u8"Giá (đ)",110,ImGuiTableColumnFlags_WidthFixed},
            {u8"Trạng thái",140,ImGuiTableColumnFlags_WidthFixed},{u8"Lý do",150,ImGuiTableColumnFlags_WidthStretch,0.5f,true}};
        Widgets::Table("booking_table",cols,rows_,table_,[](const auto& row,int col){
            if(col==6){Widgets::BookingStatusBadge(row.oDuLieu[col].c_str());}
            else Widgets::TextCell(row.oDuLieu[col].c_str(),0.5f,col==1||col==2||col==7);
        },[this](const auto& row){selected_=row.id;});
        auto it=std::find_if(bookings_.begin(),bookings_.end(),[&](const auto& b){return b.maDon==selected_;});
        if(it==bookings_.end())return;
        const auto b=*it;
        ImGui::Separator();ImGui::TextWrapped(u8"Mã đơn: %s | %s | %s | %s",b.maDon.c_str(),b.tenCoSo.c_str(),b.ngay.c_str(),b.khungGio.c_str());
        const bool unresolved=b.trangThai=="CONFIRMED"||b.trangThai=="PENDING"||b.trangThai=="IN_PROGRESS"||b.trangThai=="AWAITING_COMPLETION";
        if(b.trangThai=="AWAITING_COMPLETION"){
            if(Widgets::NutChinh(u8"Xác nhận hoàn thành")){action_=0;reason_.clear();Widgets::MoModalXacNhan(u8"Xử lý đơn đặt");}
            Widgets::CungHangNeuVua(115);
            if(Widgets::NutPhu(u8"Không đến")){action_=1;reason_.clear();Widgets::MoModalXacNhan(u8"Xử lý đơn đặt");}
        }
        if(unresolved){
            Widgets::CungHangNeuVua(90);
            if(Widgets::NutNguyHiem(u8"Hủy đơn")){action_=2;reason_.clear();Widgets::MoModalXacNhan(u8"Xử lý đơn đặt");}
        }
    });
    if(Widgets::BeginModal(u8"Xử lý đơn đặt",460)){
        ImGui::TextWrapped(u8"Đơn %s: %s",selected_.c_str(),action_==0?u8"Xác nhận đã sử dụng sân":action_==1?u8"Xác nhận khách không đến":u8"Hủy đơn");
        if(action_==2)Widgets::InputText(u8"Lý do hủy (*)","##owner_reason",reason_);
        if(Widgets::NutChinh(u8"Xác nhận")){
            auto& f=GUI::App::Facade::getInstance();
            auto result=action_==0?f.xacNhanDaHoanThanhDon(selected_):f.xuLyDon(selected_,action_==1,reason_);
            if(result.ok){reload();ImGui::CloseCurrentPopup();Widgets::ToastThanhCong(u8"Đã cập nhật đơn đặt.");}
            else Widgets::ToastLoi(result.loi);
        }
        Widgets::CungHangNeuVua(100);
        if(Widgets::NutPhu(u8"Quay lại"))ImGui::CloseCurrentPopup();
        Widgets::EndModal();
    }
}
}
