#include "GUI/App/Facade.h"

#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "Core/DateTime.h"
#include "Service/VenueRules.h"
#include "Core/HashTable.h"
#include "Field/Field.h"
#include "GUI/App/Session.h"
#include "GUI/App/FacadeMappers.h"

namespace GUI::App {

using namespace detail;

std::vector<KhachHangInfo> Facade::getDanhSachKhachHang() const { return getDanhSachKhachHangCuaChuSan(); }

std::vector<KhachHangInfo> Facade::getDanhSachKhachHangCuaChuSan(const std::string& facilityId) const {
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return {};
    std::unordered_map<std::string, KhachHangInfo> booked;
    for (const auto& b : danhSachDonDat_) if (b.ownerUserId == owner->get_user_id() &&
        (facilityId.empty() || b.facilityId == facilityId)) {
        auto& stats = booked[b.customerId];
        VenueBookingRecord v;v.date=b.ngay;v.startTime=b.gioBatDau;v.endTime=b.gioKetThuc;v.status=b.trangThai;
        const auto st=BookingService::effectiveStatus(v);
        if(st=="CANCELLED") ++stats.soLanHuy;
        else if(st=="COMPLETED") ++stats.soLanDat;
        else if(st=="NO_SHOW") ++stats.khongDen;
        else if(st=="AWAITING_COMPLETION") ++stats.choHoanThanh;
        else ++stats.sapToi;
    }
    std::vector<KhachHangInfo> list;
    for (auto kh : danhSachKhachHang_) {
        const auto it = booked.find(kh.id);
        if (it == booked.end()) continue;
        kh.soLanDat = it->second.soLanDat; kh.soLanHuy = it->second.soLanHuy;
        kh.sapToi=it->second.sapToi;kh.choHoanThanh=it->second.choHoanThanh;kh.khongDen=it->second.khongDen;
        list.push_back(kh);
    }
    return list;
}

KhachHangInfo* Facade::timKhachHangTheoSDT(const std::string& sdt) {
    // LÝ DO CHỌN: HashTable tra cứu chỉ mục khách hàng theo SĐT trong O(1).
    auto* actor=Session::getInstance().getUser();
    if(!actor||!actor->canManageVenue())return nullptr;
    const auto scoped=getDanhSachKhachHangCuaChuSan();
    if(std::none_of(scoped.begin(),scoped.end(),[&](const auto& k){return k.sdt==sdt;}))return nullptr;
    size_t idx = 0;
    if (mapIndexKhachSDT_.search(sdt, idx) && idx < danhSachKhachHang_.size()) return &danhSachKhachHang_[idx];
    return nullptr;
}

std::vector<DanhGiaInfo> Facade::getDanhSachDanhGia() const {
    User* owner = Session::getInstance().getUser();
    std::vector<DanhGiaInfo> reviews;
    if (!owner) return reviews;
    for (const auto& r : danhSachDanhGia_) {
        for (const auto& f : danhSachSan_) {
            if (f.maSan == r.maSan && f.ownerUserId == owner->get_user_id()) { reviews.push_back(r); break; }
        }
    }
    return reviews;
}

float Facade::getDiemTrungBinhToanCoSo() const {
    const auto reviews = getDanhSachDanhGia();
    if (reviews.empty()) return 0.0f;
    float sum = 0.0f;
    for (const auto& review : reviews) sum += review.soSao;
    return sum / static_cast<float>(reviews.size());
}

std::map<std::string, float> Facade::getDiemTrungBinhTungSan() const {
    std::map<std::string, float> result;
    HashTable<std::string, float> ratings;
    for (const auto& s : getDanhSachSanBongCuaChuSan(true)) result[s.maSan] = 0.0f;
    std::string err;
    if (customer_service_.getAverageRatingsMap(ratings, err)) {
        for (auto& item : result) {
            float rating = 0.0f;
            if (ratings.search(item.first, rating)) item.second = rating;
        }
    }
    return result;
}

std::vector<DonDatSanInfo> Facade::getLichSuDatCuaKhach(const std::string& sdt) const {
    std::vector<DonDatSanInfo> lichSu;
    Customer customer; std::string error;
    if (!customer_service_.findCustomer(sdt, customer, error)) return lichSu;
    User* actor = Session::getInstance().getUser();
    if (!actor) return lichSu;
    for (const auto& b : danhSachDonDat_) {
        if (b.customerId != customer.getUserId()) continue;
        if (actor->get_user_id() == customer.getUserId() ||
            (actor->canManageVenue() && b.ownerUserId == actor->get_user_id())) lichSu.push_back(b);
    }
    for(auto& b:lichSu) {
        VenueBookingRecord v;v.date=b.ngay;v.startTime=b.gioBatDau;v.endTime=b.gioKetThuc;v.status=b.trangThai;
        b.trangThai=BookingService::effectiveStatus(v);
    }
    std::stable_sort(lichSu.begin(),lichSu.end(),[](const auto&a,const auto&b){
        return DateTime::toIsoDate(a.ngay)+a.gioBatDau>DateTime::toIsoDate(b.ngay)+b.gioBatDau;
    });
    return lichSu;
}

std::vector<DonDatSanInfo> Facade::getLichSuDatCuaKhachCuaChuSan(const std::string& sdt, const std::string& facilityId) const {
    User* owner = Session::getInstance().getUser();
    std::vector<DonDatSanInfo> history;
    if (!owner) return history;
    for (const auto& b : getLichSuDatCuaKhach(sdt)) if (b.ownerUserId == owner->get_user_id() && (facilityId.empty() || b.facilityId == facilityId)) history.push_back(b);
    return history;
}

std::vector<DanhGiaInfo> Facade::getDanhGiaCuaKhach(const std::string& sdt) const {
    std::vector<DanhGiaInfo> list;
    Customer customer; std::string error;
    if (!customer_service_.findCustomer(sdt, customer, error)) return list;
    User* actor = Session::getInstance().getUser();
    if (!actor) return list;
    for (const auto& r : danhSachDanhGia_) {
        if (r.sdt != customer.getUserId() && r.sdt != customer.get_phone_number()) continue;
        if (actor->get_user_id() == customer.getUserId()) list.push_back(r);
        else if (actor->canManageVenue()) {
            for (const auto& field : danhSachSan_) if (field.maSan == r.maSan && field.ownerUserId == actor->get_user_id()) { list.push_back(r); break; }
        }
    }
    return list;
}

std::vector<DanhGiaInfo> Facade::getDanhGiaCuaKhachCuaChuSan(const std::string& sdt, const std::string& facilityId) const {
    User* owner = Session::getInstance().getUser();
    std::vector<DanhGiaInfo> list;
    if (!owner) return list;
    for (const auto& r : getDanhGiaCuaKhach(sdt)) {
        for (const auto& s : danhSachSan_) {
            if (s.maSan == r.maSan && s.ownerUserId == owner->get_user_id() && (facilityId.empty() || s.facilityId == facilityId)) { list.push_back(r); break; }
        }
    }
    return list;
}

}  // namespace GUI::App
