#pragma once
#include "GUI/App/Facade.h"
#include "GUI/App/Screen.h"
#include "GUI/Widgets/Table.h"
namespace GUI::Screens::Owner {
// LÝ DO CHỌN: đơn đặt được quản lý độc lập với lịch và khung giờ hiện hành.
class BookingManagementScreen final : public GUI::App::Screen {
    std::vector<VenueFacilityRecord> facilities_;
    std::vector<GUI::App::DonDatSanInfo> bookings_;
    std::vector<Widgets::TableRow> rows_;
    Widgets::TableState table_;
    std::string facility_,date_,selected_,reason_;
    int status_=0,action_=0;
    void reload();
    void filter();
public:
    void onEnter() override;
    void render() override;
};
}
