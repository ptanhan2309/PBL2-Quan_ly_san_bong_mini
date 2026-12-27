#include "GUI/App/Facade.h"

#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "Core/DateTime.h"
#include "Field/Field.h"
#include "GUI/App/Session.h"
#include "GUI/Screens/Owner/OwnerShellScreen.h"
#include "GUI/Screens/Renter/RenterShellScreen.h"
#include "GUI/App/FacadeMappers.h"
#include "GUI/App/RuntimeEnvironment.h"
#include "GUI/Widgets/Toast.h"

namespace GUI::App {

using namespace detail;

Facade::Facade()
    : file_manager_(), account_repository_(file_manager_),
      venue_repository_(file_manager_), customer_repository_(file_manager_),
      booking_repository_(venue_repository_),
      report_repository_(venue_repository_),
      tournament_repository_(file_manager_, venue_repository_),
      field_repository_(venue_repository_),
      account_service_(account_repository_, customer_repository_),
      venue_service_(venue_repository_), customer_service_(customer_repository_),
      booking_service_(booking_repository_, customer_service_, venue_service_),
      report_service_(report_repository_),
      tournament_service_(tournament_repository_, venue_repository_),
      field_service_(field_repository_, venue_service_) {
    loadData();
}

Facade& Facade::getInstance() {
    static Facade instance;
    return instance;
}

void Facade::refreshCache() {
    std::string err;
    loiNapDuLieu_.clear();
    const auto report = [this](const std::string& message) {
        if (loiNapDuLieu_.empty()) loiNapDuLieu_ = message;
        Runtime::log("ERROR", message);
        Widgets::ThemToast(message, Widgets::LoaiToast::Loi, 6.0f);
    };
    if (!account_service_.loadAccounts(err)) {
        report(u8"Không thể nạp tài khoản: " + err);
        return;
    }
    danhSachUser_ = account_service_.getAccounts();

    User* cur = Session::getInstance().getUser();
    if (cur) {
        for (auto* node = danhSachUser_.get_head(); node; node = node->next) {
            const auto& u = node->data;
            if (u && u->get_user_id() == cur->get_user_id()) {
                Session::getInstance().login(u, u->get_account_type());
                break;
            }
        }
    }

    if (!venue_service_.initializeStorage(err)) {
        report(u8"Không thể khởi tạo dữ liệu sân: " + err);
        return;
    }

    facilitiesCache_.clear();
    LinkedList<VenueFacilityRecord> facilities;
    if (venue_service_.getFacilities(facilities, err)) {
        for (auto* n = facilities.get_head(); n; n = n->next) facilitiesCache_.push_back(n->data);
    } else { report(u8"Không thể nạp cơ sở: " + err); return; }
    std::map<std::tuple<std::string, int, int, std::string>, long long>
        updatedPriceCache;
    LinkedList<VenuePriceRecord> prices;
    if (venue_service_.getPriceMatrix(prices, err)) {
        for (auto* node = prices.get_head(); node != nullptr; node = node->next) {
            const VenuePriceRecord& price = node->data;
            updatedPriceCache[std::make_tuple(
                price.facilityKey(), price.fieldSize, price.durationMinutes,
                price.startTime
            )] = price.priceVnd;
        }
        giaMaTranCache_.swap(updatedPriceCache);
    } else {
        report(u8"Không thể nạp bảng giá sân: " + err);
    }

    danhSachSan_.clear();
    anhSanNapThanhCong_ = loadAnhSan(err);
    if (!anhSanNapThanhCong_) {
        // Ảnh là tài nguyên tùy chọn; không chặn đăng nhập và không ghi đè file hỏng.
        Runtime::log("WARN", u8"Không thể nạp đường dẫn ảnh sân: " + err);
        Widgets::ThemToast(u8"Không thể nạp ảnh sân; dùng giao diện mặc định.", Widgets::LoaiToast::CanhBao);
    }
    LinkedList<ReportFieldRecord> repFields;
    if (report_service_.loadFieldRecords(repFields, err)) {
        for (auto* n = repFields.get_head(); n; n = n->next) {
            const auto it = std::find_if(facilitiesCache_.begin(), facilitiesCache_.end(), [&](const auto& f){
                return f.facilityKey() == n->data.facilityId && f.ownerId == n->data.ownerUserId;
            });
            danhSachSan_.push_back({n->data.fieldId, n->data.ownerUserId, n->data.name,
                                    n->data.size, n->data.hourlyRateVnd,
                                    n->data.underMaintenance, n->data.rules, getAnhSan(n->data.fieldId),
                                    n->data.facilityId, it == facilitiesCache_.end() ? n->data.facilityId : it->name,
                                    it != facilitiesCache_.end() && it->active,n->data.status});
        }
    } else {
        report(u8"Không thể nạp danh sách sân: " + err);
    }

    danhSachDonDat_.clear();
    LinkedList<ReportBookingRecord> repBookings;
    if (report_service_.loadBookingRecords(repBookings, err)) {
        for (auto* n = repBookings.get_head(); n; n = n->next) {
            auto b = toBookingInfo(n->data);
            b.facilityId = n->data.facilityId;
            for (const auto& f : facilitiesCache_) if (f.facilityKey() == b.facilityId) {
                b.tenCoSo = f.name; break;
            }
            danhSachDonDat_.push_back(b);
        }
    } else {
        report(u8"Không thể nạp lịch sử đặt sân: " + err);
    }

    for (const auto& kh : danhSachKhachHang_) {
        mapIndexKhachSDT_.remove(kh.sdt);
    }
    danhSachKhachHang_.clear();
    LinkedList<Customer> customers;
    if (!customer_service_.getAllCustomers(customers, err)) {
        report(u8"Không thể nạp danh sách khách hàng: " + err);
    }
    for (auto* n = customers.get_head(); n; n = n->next) {
        KhachHangInfo kh{n->data.getUserId(), n->data.get_name(), n->data.get_phone_number(),
                         n->data.getBookingCount(), n->data.getCancelCount()};
        mapIndexKhachSDT_.insert(kh.sdt, danhSachKhachHang_.size());
        danhSachKhachHang_.push_back(kh);
    }

    danhSachDanhGia_.clear();
    LinkedList<Review> reviews;
    if (!customer_service_.getAllReviews(reviews, err)) {
        report(u8"Không thể nạp đánh giá: " + err);
    }
    for (auto* n = reviews.get_head(); n; n = n->next) {
        danhSachDanhGia_.push_back({n->data.getReviewId(), n->data.getCustomerName(),
                                   n->data.getCustomerId(), n->data.getFieldId(),
                                   n->data.getRating(), n->data.getCreatedAt(), n->data.getComment()});
    }

    danhSachGiaiDau_.clear();
    LinkedList<Tournament> tourList;
    if (!tournament_service_.loadAllTournaments(tourList, err)) {
        report(u8"Không thể nạp danh sách giải đấu: " + err);
    }
    for (auto* n = tourList.get_head(); n; n = n->next) {
        auto g=toGiaiDauInfo(n->data);
        for (const auto& kh:danhSachKhachHang_) if(kh.id==g.requesterId) {g.sdtKhach=kh.sdt;break;}
        danhSachGiaiDau_.push_back(g);
    }
    hangDoiChoDuyet_ = TournamentService::taoHangDoiChoDuyet(tourList);
}
KetQua Facade::loadData() {
    if (!daNapDuLieu_) {
        refreshCache();
        daNapDuLieu_ = true;
    }
    return {loiNapDuLieu_.empty(), loiNapDuLieu_};
}

KetQua Facade::saveData() {
    if (!loiNapDuLieu_.empty()) return {false, u8"Không lưu cache vì lần nạp dữ liệu gần nhất gặp lỗi."};
    // Không ghi đè file ảnh chưa đọc được. Các thao tác sửa ảnh đã lưu bền vững tại chỗ.
    if (!anhSanNapThanhCong_) return {true, ""};
    std::string error;
    if (!saveAnhSan(error)) {
        Runtime::log("ERROR", u8"Không thể lưu đường dẫn ảnh sân: " + error);
        return {false, u8"Không thể lưu đường dẫn ảnh sân: " + error};
    }
    return {true, ""};
}

}  // namespace GUI::App
