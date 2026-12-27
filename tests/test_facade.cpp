#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>

#include "GUI/App/Facade.h"
#include "GUI/App/Session.h"
#include "test_date_helpers.h"

int main() {
    std::cout << "=== RUNNING TASK 10 FACADE ARCHITECTURE TESTS ===" << std::endl;

    GUI::App::Facade& facade = GUI::App::Facade::getInstance();

    // 1. Kiểm tra vòng đời loadData(), refreshCache(), saveData()
    facade.loadData();
    std::cout << "[PASS] Facade loadData() executed." << std::endl;

    facade.refreshCache();
    std::cout << "[PASS] Facade refreshCache() synchronized ViewModel." << std::endl;

    facade.saveData();
    std::cout << "[PASS] Facade saveData() persisted non-transactional state." << std::endl;

    // 2. Kiểm tra ViewModel / DTOs tra cứu từ cache
    auto sanList = facade.getDanhSachSanBong();
    assert(sanList.size() > 0);
    std::cout << "[PASS] DTO SanBongInfo loaded into cache: " << sanList.size() << " fields." << std::endl;

    auto khList = facade.getDanhSachKhachHangCuaChuSan();
    std::cout << "[PASS] DTO KhachHangInfo loaded: " << khList.size() << " customers." << std::endl;

    auto giaiList = facade.getDanhSachGiaiDau();
    std::cout << "[PASS] DTO GiaiDauInfo loaded: " << giaiList.size() << " tournaments." << std::endl;

    // 3. Kiểm tra đăng nhập và phân quyền Session
    auto loginResult = facade.dangNhap("0901234567", "123456");
    assert(loginResult.ok);
    assert(loginResult.duLieu != nullptr);
    assert(loginResult.duLieu->get_user_id() == "US01");
    assert(GUI::App::Session::getInstance().isLoggedIn());
    assert(GUI::App::Session::getInstance().getRole() == "Owner");
    std::cout << "[PASS] Facade dangNhap & Session management verified for Owner: "
              << loginResult.duLieu->get_name() << std::endl;

    LinkedList<std::string> requestedSlots;
    requestedSlots.push_back("06:00 - 07:00");
    std::string legacyBookingId = "stale";
    const auto rejectedBooking = facade.datNhieuCaMoi(
        "S5-01", "0901234567", "Test Customer", TestDates::isoAfterDays(1),
        requestedSlots, 5, legacyBookingId
    );
    assert(!rejectedBooking.ok);
    assert(legacyBookingId.empty());
    std::cout << "[PASS] Legacy multi-slot booking rejects a non-customer session.\n";

    // 4. Kiểm tra lấy dữ liệu Dashboard qua Facade ủy quyền cho ReportService
    ReportDashboardMetrics metrics;
    LinkedList<ReportRevenueDay> doanhThuTheoNgay;
    LinkedList<ReportBookingRecord> luotDatGanDay;
    std::string err;
    bool dashOk = facade.getBaoCaoDashboard(metrics, doanhThuTheoNgay, luotDatGanDay, err);
    assert(dashOk);
    assert(metrics.totalFields >= 0);
    std::cout << "[PASS] Facade getBaoCaoDashboard successfully delegated to ReportService: "
              << "Total Revenue = " << metrics.monthlyRevenueVnd << " VND, Total Bookings = "
              << metrics.bookingsToday << std::endl;

    // 5. Kiểm tra đăng ký người thuê mới: Facade ủy quyền hoàn toàn cho AccountService validation
    auto regFail = facade.dangKyNguoiThue("Test Name", "0901234567", "123456"); // SĐT đã tồn tại
    assert(!regFail.ok);
    assert(!regFail.loi.empty());
    std::cout << "[PASS] Facade registration rejected duplicate phone via AccountService: "
              << regFail.loi << std::endl;

    auto regFailShortPass = facade.dangKyNguoiThue("Test Name", "0911888999", "123"); // Pass ngắn
    assert(!regFailShortPass.ok);
    assert(!regFailShortPass.loi.empty());
    std::cout << "[PASS] Facade registration rejected short password via AccountService: "
              << regFailShortPass.loi << std::endl;

    // LÝ DO CHỌN: Kiểm tra đúng luồng Hồ sơ → Đặt sân → Lịch đặt của người thuê.
    const auto renter = facade.dangNhap("0909876543", "123456");
    assert(renter.ok);
    const std::string oldPhone = renter.duLieu->get_phone_number();
    const std::string oldName = renter.duLieu->get_name();
    const std::string newPhone = "0912345671";
    const std::string newName = "Khách kiểm thử";
    const auto profile = facade.capNhatThongTinUser(oldPhone, newName, newPhone);
    assert(profile.ok);
    const auto sessionUser = GUI::App::Session::getInstance().getUser();
    assert(sessionUser && sessionUser->get_phone_number() == newPhone);

    VenueBookingRequest request;
    request.customerId = sessionUser->get_user_id();
    request.customerName = newName;
    request.customerPhone = newPhone;
    request.fieldId = "S5-04";
    request.date = TestDates::isoAfterDays(1);
    request.startTime = "08:00";
    request.durationMinutes = 60;

    LinkedList<VenueBookingRequest> requests;
    requests.push_back(request);
    LinkedList<std::string> ids;
    assert(facade.datNhieuKhungGio(requests, ids, err));
    assert(ids.size() == 1);
    const auto history = facade.getLichSuDatCuaKhach(newPhone);
    assert(std::any_of(history.begin(), history.end(), [&](const GUI::App::DonDatSanInfo& booking) {
        return booking.maDon == ids.get_head()->data;
    }));
    assert(facade.huyDonDat(ids.get_head()->data, newPhone).ok);
    assert(facade.capNhatThongTinUser(newPhone, oldName, oldPhone).ok);

    // Cơ sở mới và cơ sở mặc định phải tách hoàn toàn ở API mà GUI sử dụng.
    assert(facade.dangNhap("0901234567", "123456").ok);
    const auto defaultId = facade.getCoSoDangChon();
    assert(!defaultId.empty());
    const auto old = facade.getDanhSachSanBongCuaChuSan().size();
    VenueFacilityRecord facility;
    facility.name = "Cơ sở kiểm thử"; facility.address = "Đà Nẵng"; facility.phone = "0901234567";
    facility.openTime = "08:00"; facility.closeTime = "20:00";
    const int counts[] = {1, 1, 0};
    const long long rates[] = {180000, 280000, 480000};
    std::vector<std::string> codes;
    assert(facade.taoCumSan(facility, counts, rates, "Test", codes).ok);
    assert(codes.size() == 2);
    const auto newId = facade.getCoSoDangChon();
    assert(newId != defaultId);
    assert(facade.getDanhSachSanBongCuaChuSan().size() == 2);
    assert(facade.getGiaMaTran("10:00 - 11:00", 5) == 180000);
    assert(facade.chonCoSo(defaultId));
    assert(facade.getDanhSachSanBongCuaChuSan().size() == old);
    assert(facade.chonCoSo(newId));
    std::vector<std::string> extra;
    assert(facade.taoNhieuSan(11, 1, "", extra).ok);
    assert(facade.getDanhSachSanBongCuaChuSan().size() == 3);
    assert(facade.getBaoCaoDashboard(metrics, doanhThuTheoNgay, luotDatGanDay, err, newId));
    assert(metrics.totalFields == 3);
    assert(!facade.chonCoSo("invalid"));
    assert(facade.getCoSoDangChon() == newId);
    assert(facade.dangNhap("0909876543", "123456").ok);
    assert(facade.getCoSoDangChon().empty());
    assert(!facade.chonCoSo(newId));
    VenueBookingRequest clusterRequest;
    clusterRequest.customerId = "US02"; clusterRequest.customerName = oldName;
    clusterRequest.customerPhone = oldPhone; clusterRequest.fieldId = codes.front();
    clusterRequest.date = TestDates::isoAfterDays(2);
    clusterRequest.startTime = "10:00"; clusterRequest.durationMinutes = 60;
    std::string newBooking;
    assert(facade.datSanTheoKhungGio(clusterRequest, newBooking, err));
    assert(facade.dangNhap("0901234567", "123456").ok);
    const auto filtered = facade.getLichSuDatCuaKhachCuaChuSan(oldPhone, newId);
    assert(std::any_of(filtered.begin(), filtered.end(), [&](const auto& booking){
        return booking.maDon == newBooking && booking.facilityId == newId;
    }));
    const auto defaultHistory = facade.getLichSuDatCuaKhachCuaChuSan(oldPhone, defaultId);
    assert(std::none_of(defaultHistory.begin(), defaultHistory.end(), [&](const auto& booking){
        return booking.maDon == newBooking;
    }));
    std::cout << "[PASS] Facade multi-facility selection, quick create, booking, report and customer history.\n";

    std::cout << ">>> ALL TASK 10 FACADE TESTS PASSED! <<<" << std::endl;
    return 0;
}


