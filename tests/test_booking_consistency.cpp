#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "Account/Customer.h"
#include "Booking/Booking.h"
#include "Booking/BookingDetail.h"
#include "Core/DateTime.h"
#include "Core/LinkedList.h"
#include "Repository/BookingRepository.h"
#include "Repository/CustomerRepository.h"
#include "Repository/VenueRepository.h"
#include "Service/BookingService.h"
#include "Service/CustomerService.h"
#include "Service/VenueService.h"
#include "Storage/FileManager.h"
#include "test_date_helpers.h"

namespace fs = std::filesystem;

// LÝ DO CHỌN: Hủy và hoàn thành còn ghi thống kê khách. Mỗi lần test dùng một bản sao toàn bộ dữ liệu.
class StorageBackupGuard {
    fs::path original_ = fs::current_path();
    fs::path temporary_ = fs::temp_directory_path() /
        ("pbl2-booking-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

public:
    StorageBackupGuard() {
        if (!fs::create_directory(temporary_)) throw std::runtime_error("Thư mục kiểm thử đã tồn tại.");
        fs::copy(original_ / "data", temporary_ / "data", fs::copy_options::recursive);
        fs::current_path(temporary_);
    }

    ~StorageBackupGuard() {
        fs::current_path(original_);
        std::error_code error;
        fs::remove_all(temporary_, error);
    }

    void restore() const {
        const fs::path target = temporary_ / "data/bookings.txt";
        fs::remove(target);
        fs::copy_file(original_ / "data/bookings.txt", target);
    }

    std::string currentBookings() const {
        std::ifstream file("data/bookings.txt", std::ios::binary);
        std::ostringstream contents;
        contents << file.rdbuf();
        return contents.str();
    }
};

void runConsistencyTests() {
    StorageBackupGuard guard;

    FileManager fileManager;
    CustomerRepository customerRepo(fileManager);
    CustomerService customerService(customerRepo);
    VenueRepository venueRepository(fileManager);
    VenueService venueService(venueRepository);
    BookingRepository bookingRepo(venueRepository);
    BookingService bookingService(bookingRepo, customerService, venueService);

    const std::string testField = "S5-04";
    const std::string testCustId = "US02";
    const std::string testCustName = "Trần Văn Thuê";
    const std::string testCustPhone = "0909876543";
    const std::string today = DateTime::today();
    const std::string firstTestDate = TestDates::addDays(today, 1);
    const std::string secondTestDate = TestDates::addDays(today, 2);
    const std::string thirdTestDate = TestDates::addDays(today, 3);

    // =========================================================================
    // TEST 1: Tạo một booking thành công
    // =========================================================================
    std::cout << "[TEST 1] Tao mot booking thanh cong...\n";
    {
        guard.restore();
        VenueBookingRequest req;
        req.customerId = testCustId;
        req.customerName = testCustName;
        req.customerPhone = testCustPhone;
        req.fieldId = testField;
        req.date = firstTestDate;
        req.startTime = "08:00";
        req.durationMinutes = 60;

        std::string bookingId, err;
        bool ok = bookingService.createBooking(req, bookingId, err);
        assert(ok && "createBooking that bai!");
        assert(!bookingId.empty() && "bookingId khong duoc rong!");

        // Kiem tra don trong Bookings
        LinkedList<VenueBookingRecord> records;
        assert(bookingRepo.loadAll(records, err));
        bool foundBooking = false;
        for (auto* n = records.get_head(); n != nullptr; n = n->next) {
            if (n->data.bookingId == bookingId) {
                foundBooking = true;
                assert(n->data.status == "CONFIRMED");
                assert(n->data.priceVnd == 250000);
                break;
            }
        }
        assert(foundBooking && "Booking khong duoc tim thay trong kho luu tru!");
        auto checkSaved = [&](const std::string& id, const std::string& date, const std::string& status) {
            assert(bookingRepo.loadAll(records, err));
            const auto* record = records.findIf([&id](const VenueBookingRecord& r) { return r.bookingId == id; });
            assert(record && record->status == status && record->date == date);
            assert(record->fieldId == testField && record->ownerId == "US09" && record->customerId == testCustId);
            assert(record->customerName == testCustName && record->customerPhone == testCustPhone);
            assert(record->startTime == "08:00" && record->endTime == "09:00");
            assert(record->durationMinutes == 60 && record->priceVnd == 250000);
            return *record;
        };
        VenueBookingRecord past = checkSaved(bookingId, firstTestDate, "CONFIRMED");
        assert(bookingService.cancelBooking(bookingId, testCustId, err));
        checkSaved(bookingId, firstTestDate, "CANCELLED");

        // Dựng ca đã kết thúc từ dữ liệu vừa đọc để kiểm tra hoàn thành qua service.
        past.bookingId = "TEST-COMPLETE";
        past.date = "2001-01-01";
        past.status = u8"Đã xác nhận";
        records.push_back(past);
        assert(bookingRepo.saveAll(records, err));
        assert(bookingService.completeBooking(past.ownerId, past.bookingId, err));
        checkSaved(past.bookingId, past.date, "COMPLETED");
        std::cout << "  -> Dat don thanh cong: " << bookingId << "\n";
    }

    // =========================================================================
    // TEST 2: Tao nhieu booking thanh cong trong mot batch
    // =========================================================================
    std::cout << "[TEST 2] Tao nhieu booking thanh cong (batch consecutive)...\n";
    {
        guard.restore();
        LinkedList<VenueBookingRequest> batchReqs;
        VenueBookingRequest r1;
        r1.customerId = testCustId; r1.customerName = testCustName; r1.customerPhone = testCustPhone;
        r1.fieldId = testField; r1.date = secondTestDate; r1.startTime = "08:00"; r1.durationMinutes = 60;
        batchReqs.push_back(r1);

        VenueBookingRequest r2;
        r2.customerId = testCustId; r2.customerName = testCustName; r2.customerPhone = testCustPhone;
        r2.fieldId = testField; r2.date = secondTestDate; r2.startTime = "09:00"; r2.durationMinutes = 60;
        batchReqs.push_back(r2);

        LinkedList<std::string> bIds;
        std::string err;
        bool ok = bookingService.createBookings(batchReqs, bIds, err);
        assert(ok && "createBookings batch that bai!");
        assert(bIds.size() == 2 && "So luong bookingIds tao ra phai bang 2!");

        // Kiểm tra cả hai booking được lưu với giá chuẩn.
        for (auto* n = bIds.get_head(); n != nullptr; n = n->next) {
            Booking loadedBooking;
            assert(bookingRepo.findById(n->data, loadedBooking, err));
            assert(loadedBooking.calculateTotalVnd() == 250000);
        }
        std::cout << "  -> Batch thanh cong 2 ca lien tiep.\n";
    }

    // =========================================================================
    // TEST 3: Rollback batch khi ca thứ hai trùng lịch
    // =========================================================================
    std::cout << "[TEST 3] Rollback batch khi ca thứ hai trùng lịch...\n";
    {
        guard.restore();
        // Tạo trước một đơn tại 09:00 ở ngày thứ ba của bộ kiểm thử.
        VenueBookingRequest preReq;
        preReq.customerId = testCustId; preReq.customerName = testCustName; preReq.customerPhone = testCustPhone;
        preReq.fieldId = testField; preReq.date = thirdTestDate; preReq.startTime = "09:00"; preReq.durationMinutes = 60;
        std::string existingId, err;
        assert(bookingService.createBooking(preReq, existingId, err));

        const std::string bookingsSnapshot = guard.currentBookings();

        // Gui yeu cau batch gom 2 ca: 08:00 (trong) va 09:00 (da bi chiem)
        LinkedList<VenueBookingRequest> batchReqs;
        VenueBookingRequest r1 = preReq; r1.startTime = "08:00";
        VenueBookingRequest r2 = preReq; r2.startTime = "09:00";
        batchReqs.push_back(r1);
        batchReqs.push_back(r2);

        LinkedList<std::string> bIds;
        bool ok = bookingService.createBookings(batchReqs, bIds, err);
        assert(!ok && "Yeu cau trung lich phai bi tu choi!");
        assert(bIds.isEmpty() && "Danh sach bIds phai rong sau khi tu choi!");

        // Dam bao du lieu nguyen ven: ca 08:00 KHONG bi ghi do dang
        assert(guard.currentBookings() == bookingsSnapshot);
        std::cout << "  -> Batch được rollback nguyên vẹn khi ca thứ hai trùng lịch.\n";
    }

    std::cout << "[TEST 3B] Batch tu choi khi thong tin khach khong dong nhat...\n";
    {
        guard.restore();
        const std::string bookingsBefore = guard.currentBookings();

        VenueBookingRequest firstRequest;
        firstRequest.customerId = testCustId;
        firstRequest.customerName = testCustName;
        firstRequest.customerPhone = testCustPhone;
        firstRequest.fieldId = testField;
        firstRequest.date = thirdTestDate;
        firstRequest.startTime = "10:00";
        firstRequest.durationMinutes = 60;

        VenueBookingRequest secondRequest = firstRequest;
        secondRequest.startTime = "11:00";
        secondRequest.customerPhone = "0900000000";

        LinkedList<VenueBookingRequest> batchRequests;
        batchRequests.push_back(firstRequest);
        batchRequests.push_back(secondRequest);
        LinkedList<std::string> bookingIds;
        std::string error;
        assert(!bookingService.createBookings(batchRequests, bookingIds, error));
        assert(bookingIds.isEmpty());
        assert(guard.currentBookings() == bookingsBefore);
    }

    std::cout << "[TEST 3C] Tu choi booking khi thong tin khach khong khop tai khoan...\n";
    {
        guard.restore();
        const std::string bookingsBefore = guard.currentBookings();

        VenueBookingRequest request;
        request.customerId = testCustId;
        request.customerName = testCustName;
        request.customerPhone = "0900000000";
        request.fieldId = testField;
        request.date = thirdTestDate;
        request.startTime = "10:00";
        request.durationMinutes = 60;

        std::string bookingId;
        std::string error;
        assert(!bookingService.createBooking(request, bookingId, error));
        assert(error.find(u8"không khớp") != std::string::npos);
        assert(guard.currentBookings() == bookingsBefore);
    }

    std::cout << "\n>>> BOOKING CONSISTENCY TESTS PASSED! <<<\n";
}

int main() {
    std::cout << "=== CORE BUSINESS INTEGRATION: BOOKING CONSISTENCY ===\n";
    try {
        runConsistencyTests();
    } catch (const std::exception& ex) {
        std::cerr << "EXCEPTION: " << ex.what() << "\n";
        return 1;
    }
    return 0;
}
