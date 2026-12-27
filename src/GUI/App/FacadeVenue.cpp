#include "GUI/App/Facade.h"
#include <filesystem>
#include <chrono>
#include <cctype>
#include <algorithm>
#include "GUI/Widgets/Toast.h"

#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "Core/DateTime.h"
#include "Field/Field.h"
#include "GUI/App/Session.h"
#include "GUI/App/FacadeMappers.h"

namespace GUI::App {

using namespace detail;

bool Facade::getBaoCaoDashboard(ReportDashboardMetrics& metrics, LinkedList<ReportRevenueDay>& doanhThuTheoNgay,
                                LinkedList<ReportBookingRecord>& luotDatGanDay, std::string& error, const std::string& facilityId) const {
    User* user = Session::getInstance().getUser();
    if (!user || !user->canManageVenue()) {
        error = u8"Không xác định được chủ sân đang đăng nhập.";
        return false;
    }
    if (!facilityId.empty()) {
        const auto facilities = getCoSoCuaChuSan();
        if (std::none_of(facilities.begin(), facilities.end(), [&](const auto& f){ return f.facilityKey() == facilityId; })) {
            error = "Không có quyền xem báo cáo cơ sở."; return false;
        }
    }
    return report_service_.buildOwnerDashboard(user->get_user_id(), metrics,
                                               doanhThuTheoNgay, luotDatGanDay, error, facilityId);
}

std::vector<VenueFacilityRecord> Facade::getCoSoCuaChuSan() const {
    std::vector<VenueFacilityRecord> result;
    const auto* user = Session::getInstance().getUser();
    if (user && user->canManageVenue())
        for (const auto& f : facilitiesCache_) if (f.ownerId == user->get_user_id()) result.push_back(f);
    return result;
}
std::string Facade::getCoSoDangChon() const {
    const auto* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return "";
    const auto& id = Session::getInstance().getFacilityId();
    for (const auto& f : facilitiesCache_) if (f.ownerId == owner->get_user_id() &&
        (id.empty() || f.facilityKey() == id)) return f.facilityKey();
    return ""; // Không âm thầm chuyển sang cơ sở khác khi khóa không hợp lệ.
}
bool Facade::chonCoSo(const std::string& id) {
    for (const auto& f : getCoSoCuaChuSan()) if (f.facilityKey() == id) {
        Session::getInstance().setFacilityId(id); return true;
    }
    return false;
}
KetQua Facade::taoCumSan(VenueFacilityRecord facility, const int (&counts)[3],
                         const long long (&rates)[3], const std::string& rules,
                         std::vector<std::string>& outFields) {
    outFields.clear();
    const auto* user = Session::getInstance().getUser();
    if (!user || !user->canManageVenue()) return {false, "Cần đăng nhập bằng tài khoản chủ sân."};
    LinkedList<std::string> ids;
    std::string error, facilityId;
    if (!venue_service_.createFacility(user->get_user_id(), facility, counts, rates, rules, facilityId, ids, error))
        return {false, error};
    for (auto* n = ids.get_head(); n; n = n->next) outFields.push_back(n->data);
    refreshCache();
    if (!chonCoSo(facilityId)) {
        Widgets::ToastLoi("Đã lưu cơ sở nhưng không thể nạp lại dữ liệu; hãy khởi động lại.");
        return {true, ""};
    }
    return {true, ""};
}
KetQua Facade::doiTrangThaiCoSo(bool active) {
    const auto* user = Session::getInstance().getUser();
    if (!user || !user->canManageVenue()) return {false, "Cần đăng nhập bằng tài khoản chủ sân."};
    std::string error;
    if (!venue_service_.setFacilityActive(user->get_user_id(), getCoSoDangChon(), active, error)) return {false,error};
    refreshCache(); return {true,""};
}
bool Facade::getDanhSachCoSo(LinkedList<VenueFacilityRecord>& f, std::string& err) const { return venue_service_.getFacilities(f, err); }

bool Facade::getGiaThapNhatCoSo(const std::string& ownerId, long long& giaVnd, std::string& err) const { return venue_service_.getLowestPrice(ownerId, giaVnd, err); }

bool Facade::getDanhSachSanTheoCoSo(const std::string& ownerId, int loaiSan, bool gomSanKhongNhanDat,
                                     LinkedList<VenueFieldRecord>& fields, std::string& err) const { return venue_service_.getFields(ownerId, loaiSan, gomSanKhongNhanDat, fields, err); }

bool Facade::getKhungGioSan(const std::string& fieldId, const std::string& ngay, int thoiLuongPhut,
                           LinkedList<VenueSlotRecord>& slots, std::string& err, bool choPhepNgayQuaKhu) const { return venue_service_.getSlots(fieldId, ngay, thoiLuongPhut, slots, err, choPhepNgayQuaKhu); }

bool Facade::goiYKhungGio(const SuggestionRequest& request,
                          LinkedList<SlotSuggestion>& suggestions,
                          std::string& err) const {
    return SuggestionService(venue_repository_).suggest(request, suggestions, err);
}

bool Facade::datSanTheoKhungGio(const VenueBookingRequest& req, std::string& bId, std::string& err) {
    bId.clear(); User* actor = Session::getInstance().getUser();
    if (!actor || !actor->canUseRenterServices() || req.customerId != actor->get_user_id()) {
        err = "Vui lòng sử dụng tài khoản người thuê để đặt sân"; return false;
    }
    if (!booking_service_.createBooking(req, bId, err)) return false;
    refreshCache();
    return true;
}

bool Facade::datNhieuKhungGio(const LinkedList<VenueBookingRequest>& reqs, LinkedList<std::string>& bIds, std::string& err) {
    bIds.clear(); User* actor = Session::getInstance().getUser();
    if (!actor || !actor->canUseRenterServices()) { err = "Vui lòng đăng nhập bằng tài khoản người thuê"; return false; }
    for (auto* n = reqs.get_head(); n; n = n->next) {
        if (n->data.customerId != actor->get_user_id()) { err = "Thông tin người đặt không khớp tài khoản hiện tại"; return false; }
    }
    if (!booking_service_.createBookings(reqs, bIds, err)) return false;
    refreshCache();
    return true;
}

bool Facade::capNhatGiaCoSo(int loaiSan, int thoiLuongPhut, const std::string& gioBatDau,
                           long long giaVnd, std::string& error) {
    User* user = Session::getInstance().getUser();
    if (!user || !user->canManageVenue()) {
        error = "Cần đăng nhập bằng tài khoản chủ sân để sửa bảng giá.";
        return false;
    }
    if (getCoSoDangChon().empty()) { error = "Chưa chọn cơ sở."; return false; }
    if (!venue_service_.setFieldPrice(user->get_user_id(), loaiSan, thoiLuongPhut, gioBatDau, giaVnd, error, false, getCoSoDangChon())) return false;
    refreshCache();
    return true;
}
std::vector<SanBongInfo> Facade::getDanhSachSanBong() const { return danhSachSan_; }

std::vector<SanBongInfo> Facade::getDanhSachSanBongCuaChuSan(bool allFacilities) const {
    User* user = Session::getInstance().getUser();
    std::vector<SanBongInfo> fields;
    if (!user || !user->canManageVenue()) return fields;
    for (const auto& f : danhSachSan_) if (f.ownerUserId == user->get_user_id() && (allFacilities || f.facilityId == getCoSoDangChon())) fields.push_back(f);
    return fields;
}

SanBongInfo* Facade::getSanBong(const std::string& maSan) {
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return nullptr;
    for (auto& s : danhSachSan_) {
        if (s.maSan == maSan && s.ownerUserId == owner->get_user_id()) return &s;
    }
    return nullptr;
}

KetQua Facade::taoNhieuSan(int loaiSan, int soLuong, const std::string& quyDinh,
                           std::vector<std::string>& outMaSan) {
    outMaSan.clear();
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return {false, u8"Vui lòng đăng nhập bằng tài khoản chủ sân trước khi tạo sân."};
    LinkedList<std::string> ids;
    std::string error;
    if (!venue_service_.addFields(owner->get_user_id(), getCoSoDangChon(), loaiSan, soLuong, quyDinh, ids, error)) {
        return {false, error};
    }
    for (auto* n = ids.get_head(); n; n = n->next) outMaSan.push_back(n->data);
    refreshCache();
    return {true, ""};
}

KetQua Facade::suaSanBong(const std::string& maSan, const std::string& tenSan, int loaiSan, int giaThue) {
    (void)giaThue;
    auto* san = getSanBong(maSan);
    if (!san) return {false, u8"Không tìm thấy sân bóng với mã: " + maSan};
    User* owner = Session::getInstance().getUser();
    if (!owner) return {false, u8"Vui lòng đăng nhập lại."};

    VenueFieldRecord updated{maSan, owner->get_user_id(), tenSan, loaiSan, san->fieldStatus, san->quyDinh, san->facilityId};
    std::string error;
    if (!field_service_.updateField(owner->get_user_id(), updated, error)) return {false, error};
    refreshCache();
    return {true, ""};
}

KetQua Facade::toggleBaoTriSan(const std::string& maSan) {
    auto* san = getSanBong(maSan);
    if (!san) return {false, u8"Không tìm thấy sân bóng với mã: " + maSan};
    User* owner = Session::getInstance().getUser();
    if (!owner) return {false, u8"Vui lòng đăng nhập lại."};

    FieldStatus status = san->dangBaoTri ? FieldStatus::ACTIVE : FieldStatus::MAINTENANCE;
    std::string error;
    if (!field_service_.setFieldStatus(owner->get_user_id(), maSan, status, error)) return {false, error};
    refreshCache();
    return {true, ""};
}

KetQua Facade::xoaSanBong(const std::string& maSan) {
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return {false, u8"Vui lòng đăng nhập bằng tài khoản chủ sân."};
    std::string error;
    if (!field_service_.deleteField(owner->get_user_id(), maSan, error)) return {false, error};
    refreshCache();
    return {true, ""};
}

bool Facade::loadAnhSan(std::string& error) {
    LinkedList<VenueFieldImageRecord> records;
    if (!venue_service_.loadFieldImages(records, error)) return false;
    std::map<std::string, std::string> loadedImages;
    for (auto* node = records.get_head(); node != nullptr; node = node->next) {
        loadedImages[node->data.fieldId] = node->data.path;
    }
    // Không gán đường dẫn ảnh mẫu không có trong assets; giao diện dùng minh họa mặc định.
    mapAnhSan_.swap(loadedImages);
    return true;
}

bool Facade::saveAnhSan(std::string& error) {
    LinkedList<VenueFieldImageRecord> records;
    for (const auto& pair : mapAnhSan_) {
        records.push_back({pair.first, pair.second});
    }
    return venue_service_.saveFieldImages(records, error);
}

KetQua Facade::uploadAnhSan(const std::string& maSan, const std::string& duongDanAnh) {
    if (!anhSanNapThanhCong_) return {false, u8"Chưa đọc được dữ liệu ảnh. Hãy kiểm tra file trước khi sửa."};
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) {
        return {false, u8"Vui lòng đăng nhập bằng tài khoản chủ sân để tải lên ảnh."};
    }
    auto* san = getSanBong(maSan);
    if (!san) {
        return {false, u8"Không tìm thấy sân bóng hoặc bạn không có quyền sửa sân này."};
    }
    std::map<std::string, std::string> updatedImages = mapAnhSan_;
    std::string stored;
    if(!duongDanAnh.empty()){
        namespace fs=std::filesystem;
        std::error_code ec;auto source=fs::u8path(duongDanAnh);
        auto ext=source.extension().u8string();std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
        if(ext!=".png" && ext!=".jpg" && ext!=".jpeg")return {false,"Chỉ hỗ trợ ảnh PNG hoặc JPEG."};
        const auto bytes=fs::file_size(source,ec);
        if(ec||bytes==0||bytes>10*1024*1024)return {false,"Không đọc được ảnh hoặc ảnh trên 10 MB."};
        fs::create_directories("assets/field_photos",ec);
        if(ec)return {false,"Không tạo được thư mục ảnh sân."};
        auto destination=fs::path("assets/field_photos")/(maSan+"-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+ext);
        if(!fs::copy_file(source,destination,fs::copy_options::none,ec)||ec)return {false,"Không sao chép được ảnh sân."};
        stored=destination.generic_u8string();
    }
    if(stored.empty())updatedImages.erase(maSan);else updatedImages[maSan]=stored;
    LinkedList<VenueFieldImageRecord> records;
    for (const auto& image : updatedImages) {
        records.push_back({image.first, image.second});
    }
    std::string error;
    if (!venue_service_.saveFieldImages(records, error)) {
        return {false, error};
    }
    mapAnhSan_ = std::move(updatedImages);
    san->hinhAnh = stored;
    return {true, ""};
}

std::string Facade::getAnhSan(const std::string& maSan) const {
    auto it = mapAnhSan_.find(maSan);
    if (it != mapAnhSan_.end()) return it->second;
    return "";
}

std::vector<KhungGioInfo> Facade::getDanhSachKhungGio(int duration) const {
    std::vector<KhungGioInfo> slots;
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return slots;
    LinkedList<VenueSlotRecord> vSlots;
    std::string error;
    if (!venue_service_.getFacilitySlots(getCoSoDangChon(), vSlots, error, duration)) return slots;
    int idx = 1;
    for (auto* n = vSlots.get_head(); n; n = n->next) {
        char idBuf[16];
        std::snprintf(idBuf, sizeof(idBuf), "KG%02d", idx++);
        const int s = gioSangPhut(n->data.startTime);
        slots.push_back({idBuf, n->data.startTime, n->data.endTime, s >= 17 * 60 && s < 21 * 60});
    }
    return slots;
}

KetQua Facade::sinhKhungGioTuDong(const std::string& gioMo, const std::string& gioDong, int buocPhut) {
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return {false, u8"Cần đăng nhập bằng tài khoản chủ sân để sửa giờ hoạt động."};
    std::string error;
    if (getCoSoDangChon().empty()) return {false, "Chưa chọn cơ sở."};
    if (!venue_service_.updateFacilityHours(owner->get_user_id(), gioMo, gioDong,
                                           buocPhut == 60 || buocPhut == 0, buocPhut == 90 || buocPhut == 0, error, getCoSoDangChon())) {
        return {false, error};
    }
    refreshCache();
    return {true, ""};
}

long long Facade::getGiaMaTran(const std::string& khungGioStr, int loaiSan) const {
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return 0;
    std::string start, end; int duration = 0;
    if (!tachKhungGio(khungGioStr, start, end, duration)) return 0;
    const auto key = std::make_tuple(getCoSoDangChon(), loaiSan, duration, start);
    const auto price = giaMaTranCache_.find(key);
    return price == giaMaTranCache_.end()
        ? 0
        : price->second;
}

KetQua Facade::capNhatGiaMaTran(const std::string& khungGioStr, int loaiSan, long long giaMoi, bool apDungTatCaCungLoai) {
    std::string start, end;
    int duration = 0;
    if (!tachKhungGio(khungGioStr, start, end, duration)) return {false, u8"Khung giờ hoặc thời lượng không hợp lệ."};
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return {false, u8"Cần đăng nhập bằng tài khoản chủ sân để sửa giá."};
    std::string error;
    if (getCoSoDangChon().empty()) return {false, "Chưa chọn cơ sở."};
    if (!venue_service_.setFieldPrice(owner->get_user_id(), loaiSan, duration, start, giaMoi, error, apDungTatCaCungLoai, getCoSoDangChon())) {
        return {false, error};
    }
    refreshCache();
    return {true, ""};
}

std::map<std::pair<std::string, std::string>, Widgets::SlotInfo> Facade::getTinhTrangSlotTheoNgay(const std::string& ngay, int duration) {
    std::map<std::pair<std::string, std::string>, Widgets::SlotInfo> maTran;
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return maTran;

    std::string error;
    int dur = duration == 0 ? venue_service_.getFacilitySlotDuration(getCoSoDangChon(), error) : duration;
    if (dur == 0) return maTran;

    LinkedList<VenueFieldRecord> fields;
    if (!venue_service_.getFields(getCoSoDangChon(), 0, true, fields, error)) return maTran;

    LinkedList<VenueSlotRecord> baseSlots;
    if (!venue_service_.getFacilitySlots(getCoSoDangChon(), baseSlots, error, dur)) return maTran;
    bool active=true; for(const auto& f:facilitiesCache_)if(f.facilityKey()==getCoSoDangChon())active=f.active;
    for (auto* fn = fields.get_head(); fn; fn = fn->next) {
        LinkedList<VenueSlotRecord> slots;
        if (fn->data.status != 0 || !active) slots = baseSlots;
        else if (!venue_service_.getSlots(fn->data.fieldId, ngay, dur, slots, error, true)) continue;
        for (auto* sn = slots.get_head(); sn; sn = sn->next) {
            std::string slotKey = sn->data.startTime + " - " + sn->data.endTime;
            Widgets::SlotInfo info;
            if (fn->data.status != 0 || !active) {
                info.status = active && fn->data.status==2?Widgets::SlotStatus::BaoTri:Widgets::SlotStatus::NgungHoatDong;
                info.ghiChu = fn->data.rules;
            } else {
                info.status = !sn->data.bookingId.empty() ? Widgets::SlotStatus::DaDat
                            : (sn->data.past ? Widgets::SlotStatus::DaQua :
                               (sn->data.available ? Widgets::SlotStatus::Trong : Widgets::SlotStatus::Unknown));
                for (const auto& g : danhSachGiaiDau_) {
                    if (!sn->data.bookingId.empty() && g.maGiai == sn->data.bookingId && g.maSan == fn->data.fieldId) {
                        info.status = Widgets::SlotStatus::GiaiDau;
                        info.tenKhachHang = g.tenGiai;
                        break;
                    }
                }
                for(const auto& b:danhSachDonDat_)if(b.maDon==sn->data.bookingId){
                    VenueBookingRecord v;v.date=b.ngay;v.startTime=b.gioBatDau;v.endTime=b.gioKetThuc;v.status=b.trangThai;
                    auto status=BookingService::effectiveStatus(v);
                    if(status=="COMPLETED")info.status=Widgets::SlotStatus::HoanThanh;
                    else if(status=="AWAITING_COMPLETION")info.status=Widgets::SlotStatus::ChoHoanThanh;
                    else if(status=="IN_PROGRESS")info.status=Widgets::SlotStatus::DangSuDung;
                    else if(status=="NO_SHOW")info.status=Widgets::SlotStatus::KhongDen;
                    info.tenKhachHang=b.tenKhachHang;info.sdt=b.sdt;break;
                }
                info.giaTien = sn->data.priceVnd;
                info.ghiChu = sn->data.bookingId;
            }
            maTran[{fn->data.fieldId, slotKey}] = info;
        }
    }
    return maTran;
}

}  // namespace GUI::App

namespace GUI::App {
KetQua Facade::savePriceBatch(const LinkedList<VenuePriceRecord>& changes) {
    auto* user=Session::getInstance().getUser();
    if(!user || !user->canManageVenue()) return {false,"Cần đăng nhập chủ sân."};
    std::string error;
    if(!venue_service_.setPrices(user->get_user_id(),getCoSoDangChon(),changes,error)) return {false,error};
    refreshCache(); return {true,loiNapDuLieu_};
}
KetQua Facade::setTrangThaiSan(const std::string& id,int status) {
    auto* user=Session::getInstance().getUser();
    if(!user || !user->canManageVenue() || status<0 || status>2) return {false,"Thao tác không hợp lệ."};
    std::string error;
    if(!field_service_.setFieldStatus(user->get_user_id(),id,static_cast<FieldStatus>(status),error)) return {false,error};
    refreshCache(); return {true,loiNapDuLieu_};
}
}
