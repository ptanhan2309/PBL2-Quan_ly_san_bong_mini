#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include <memory>

#include "Account/Customer.h"
#include "Account/Owner.h"
#include "Account/User.h"
#include "Core/DateTime.h"
#include "Customer/Review.h"
#include "Repository/AccountRepository.h"
#include "Repository/BookingRepository.h"
#include "Repository/CustomerRepository.h"
#include "Repository/TournamentRepository.h"
#include "Repository/VenueRepository.h"
#include "Service/AccountService.h"
#include "Service/BookingService.h"
#include "Service/CustomerService.h"
#include "Service/TournamentService.h"
#include "Service/VenueService.h"
#include "Storage/FileManager.h"
#include "Tournament/Tournament.h"
#include "test_date_helpers.h"

int main() {
    std::cout << "=== RUNNING TASK 07 FULL VALIDATION AND ID GENERATION TESTS ===" << std::endl;

    FileManager fm;
    std::string err;
    const std::string today = DateTime::today();

    // =========================================================================
    // 1. ACCOUNT: Sinh User ID an toàn, chống trùng, kiểm tra validation
    // =========================================================================
    std::cout << "\n--- [1. ACCOUNT VALIDATION & ID GENERATION] ---" << std::endl;
    AccountRepository accRepo(fm);
    CustomerRepository custRepo(fm);
    AccountService accService(accRepo, custRepo);
    assert(accService.loadAccounts(err));

    std::string nextId = accService.generateNextUserId();
    std::cout << "Next User ID generated: " << nextId << std::endl;
    for (auto* n = accService.getAccounts().get_head(); n; n = n->next) {
        assert(n->data->get_user_id() != nextId);
    }

    // SĐT sai format (< 10 số, không bắt đầu bằng 0, có chữ)
    assert(!accService.registerCustomer("Khach Hang", "12345", "123456", err));
    assert(!err.empty());
    assert(!accService.registerCustomer("Khach Hang", "090123456a", "123456", err));
    // Mật khẩu ngắn (< 6 ký tự)
    assert(!accService.registerCustomer("Khach Hang", "0901112233", "123", err));
    assert(!accService.registerCustomer("Khach Hang", "0901112233", "moi|123", err));
    assert(!accService.resetPassword("0909876543", "moi|123", err));
    assert(!accService.resetPassword("0909876543", "moi\n123", err));
    assert(accService.loadAccounts(err));
    assert(accService.authenticate("0909876543", "123456", err));
    // Tên trống
    assert(!accService.registerCustomer("", "0901112233", "123456", err));
    std::cout << "[PASS] Account registration validation verified." << std::endl;

    // =========================================================================
    // 2. BOOKING: Chuẩn hóa ngày giờ, kiểm tra sân bảo trì, trùng giờ, quyền hủy
    // =========================================================================
    std::cout << "\n--- [2. BOOKING VALIDATION & STATUS/TIME RULES] ---" << std::endl;
    VenueRepository venueRepo(fm);
    VenueService venueService(venueRepo);
    CustomerService custService(custRepo);
    BookingRepository bookingRepo(venueRepo);
    BookingService bookingService(bookingRepo, custService, venueService);

    // Chuẩn hóa ngày dd/MM/yyyy và YYYY-MM-DD
    std::string isoDate = DateTime::toIsoDate("25/12/2026");
    assert(isoDate == "2026-12-25");
    assert(DateTime::compareDate("25/12/2026", "2026-12-25") == 0);

    // Đặt sân trong quá khứ bị từ chối
    VenueBookingRequest pastReq;
    pastReq.customerId = "US02";
    pastReq.customerName = "Trần Văn Thuê";
    pastReq.customerPhone = "0909876543";
    pastReq.fieldId = "S5-05";
    pastReq.date = "2020-01-01";
    pastReq.startTime = "08:00";
    pastReq.durationMinutes = 60;
    std::string pastBkId;
    assert(!bookingService.createBooking(pastReq, pastBkId, err));
    std::cout << "[PASS] Blocked booking in past date: " << err << std::endl;

    // Đặt vào sân INACTIVE / bảo trì (sân S5-01 là INACTIVE)
    VenueBookingRequest maintReq = pastReq;
    maintReq.fieldId = "S5-01";
    maintReq.date = TestDates::addDays(today, 1);
    std::string maintBkId;
    assert(!bookingService.createBooking(maintReq, maintBkId, err));
    std::cout << "[PASS] Blocked booking on inactive/maintenance field: " << err << std::endl;

    LinkedList<VenueBookingRecord> bookings;
    assert(bookingRepo.loadAll(bookings, err));
    const auto originalBookings = bookings;
    bookings.push_back({"BK-TEST-PAST", "S5-04", "US09", "US02", "Khách kiểm thử",
                        "0909876543", "2020-01-01", "08:00", "09:00", 60, 100000, "CONFIRMED"});
    assert(bookingRepo.saveAll(bookings, err));
    assert(!bookingService.cancelBooking("BK-TEST-PAST", "US02", err));
    assert(err.find(u8"đã bắt đầu") != std::string::npos);
    assert(bookingRepo.loadAll(bookings, err));
    const auto* pastBooking = bookings.findIf([](const auto& item) { return item.bookingId == "BK-TEST-PAST"; });
    assert(pastBooking && pastBooking->status == "CONFIRMED");
    assert(bookingRepo.saveAll(originalBookings, err));

    // Ca đang diễn ra (đã bắt đầu, chưa kết thúc) cũng không được hủy.
    auto running = originalBookings;
    running.push_back({"BK-TEST-RUNNING", "S5-04", "US09", "US02", "Khách kiểm thử",
                       "0909876543", DateTime::today(), "00:00", "23:59", 1439, 100000, "CONFIRMED"});
    assert(bookingRepo.saveAll(running, err));
    assert(!bookingService.cancelBooking("BK-TEST-RUNNING", "US02", err));
    assert(err.find(u8"đã bắt đầu") != std::string::npos);
    assert(bookingRepo.saveAll(originalBookings, err));

    // Quyền hủy booking: Khách hàng khác không thể hủy đơn của người khác
    assert(!bookingService.cancelBooking("BK-000006", "US_WRONG_CUSTOMER", err));
    std::cout << "[PASS] Blocked cancellation by unauthorized customer: " << err << std::endl;

    // =========================================================================
    // 3. CUSTOMER: Không ghi nhận trùng booking trong thống kê
    // =========================================================================
    std::cout << "\n--- [3. CUSTOMER STATISTICS & DEDUP] ---" << std::endl;
    Customer cBefore;
    assert(custRepo.findCustomerByUserId("US02", cBefore, err));
    int bCountBefore = cBefore.getBookingCount();

    // Dọn dẹp bản ghi kiểm thử nếu có từ trước
    const std::string dedupBookingId = "BK-TEST-DEDUP-01";
    LinkedList<std::string> recLines;
    if (fm.readAllLines("data/recorded_bookings.txt", recLines, err)) {
        recLines.removeIf([&](const std::string& l) { return l.rfind(dedupBookingId + "|", 0) == 0; });
        fm.writeAllLines("data/recorded_bookings.txt", recLines, err);
    }

    // Ghi nhận lần 1 cho BK-TEST-DEDUP
    assert(custService.recordSuccessfulBooking("US02", dedupBookingId, err));
    Customer cMid;
    assert(custRepo.findCustomerByUserId("US02", cMid, err));
    assert(cMid.getBookingCount() == bCountBefore + 1);

    // Ghi nhận lần 2 cho CÙNG booking ID -> Không được tăng lần nữa (Idempotency)
    assert(custService.recordSuccessfulBooking("US02", dedupBookingId, err));
    Customer cAfter;
    assert(custRepo.findCustomerByUserId("US02", cAfter, err));
    assert(cAfter.getBookingCount() == bCountBefore + 1);
    std::cout << "[PASS] Booking statistic dedup prevents multi-counting same booking." << std::endl;

    // Khôi phục lại dữ liệu thống kê và dọn file kiểm thử
    cBefore.setStatistics(bCountBefore, cBefore.getCancelCount());
    custRepo.updateCustomer(cBefore, err);
    if (fm.readAllLines("data/recorded_bookings.txt", recLines, err)) {
        recLines.removeIf([&](const std::string& l) { return l.rfind(dedupBookingId + "|", 0) == 0; });
        fm.writeAllLines("data/recorded_bookings.txt", recLines, err);
    }

    // =========================================================================
    // 4. REVIEW: Không cho đánh giá đơn chưa hoàn tất / trùng đánh giá
    // =========================================================================
    std::cout << "\n--- [5. REVIEW VALIDATION & PERMISSION] ---" << std::endl;
    // Khách hàng chưa hoàn tất ca ở sân S5-04 không được đánh giá
    Review unearnedReview("RV-TEST", "US02", "S5-04", "BK-TEMP", 5, "2026-11-14", "Danh gia ao", "Tran Van Thue");
    assert(!custService.addReview(unearnedReview, err));
    std::cout << "[PASS] Blocked review without completed booking: " << err << std::endl;

    // Rating ngoài khoảng 1-5 sao
    Review invalidStar("RV-TEST", "US02", "S5-01", "BK-1005", 10, "2026-11-14", "Qua tot", "Tran Van Thue");
    assert(!custService.addReview(invalidStar, err));
    std::cout << "[PASS] Blocked invalid star rating: " << err << std::endl;

    // =========================================================================
    // 5. TOURNAMENT: Lịch giải, kiểm tra trùng lịch sân & đơn đặt sân
    // =========================================================================
    std::cout << "\n--- [6. TOURNAMENT VALIDATION & CONFLICTS] ---" << std::endl;
    TournamentRepository tourRepo(fm, venueRepo);
    TournamentService tourService(tourRepo, venueRepo);

    // Ngày kết thúc trước ngày bắt đầu
    Tournament invalidDatesTour(
        "GD-ERR", "0901234567", "Giai Loi Ngay", "S5-05",
        TestDates::toDayMonthYear(TestDates::addDays(today, 9)),
        TestDates::toDayMonthYear(TestDates::addDays(today, 1)), "Ghi chu",
        TournamentStatus::REQUESTED, "", "Chủ Giải", "08:00 - 10:00"
    );
    std::string outTId;
    assert(!tourService.guiYeuCauTaoGiai(invalidDatesTour, outTId, err));
    std::cout << "[PASS] Blocked tournament with end date earlier than start date: " << err << std::endl;

    // Trùng lịch với đơn đặt sân BK-000006 trên sân S5-05 ngày 2026-10-25 lúc 06:00-07:00
    Tournament conflictWithBookingTour(
        "GD-CONFLICT", "0901234567", "Giai Trung Lich Booking", "S5-05",
        "25/10/2026", "25/10/2026", "Ghi chu",
        TournamentStatus::REQUESTED, "", "Chủ Giải", "06:00 - 07:30"
    );
    assert(!tourService.checkOverlap(conflictWithBookingTour, "GD-CONFLICT", err));
    std::cout << "[PASS] Blocked tournament overlapping with active booking: " << err << std::endl;

    std::cout << "\n>>> ALL TASK 07 BUSINESS VALIDATIONS & CHECKS PASSED! <<<" << std::endl;
    return 0;
}

