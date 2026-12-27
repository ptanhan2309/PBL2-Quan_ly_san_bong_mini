#include "Service/VenueService.h"
#include <algorithm>
#include "Booking/Booking.h"
#include "Core/DateTime.h"
#include "Service/VenueRules.h"
#include "Core/IdGenerator.h"
#include "Service/AvailabilityService.h"

bool VenueService::setFieldPrice(
    const std::string& requesterOwnerId,
    int fieldSize,
    int durationMinutes,
    const std::string& startTime,
    long long priceVnd,
    std::string& error,
    bool allStarts, const std::string& facilityId
) const {
    return pricing_service_.setFieldPrice(
        requesterOwnerId, fieldSize, durationMinutes, startTime, priceVnd,
        error, allStarts, facilityId
    );
}
bool VenueService::updateFacilityHours(
    const std::string& requesterOwnerId,
    const std::string& openTime,
    const std::string& closeTime,
    bool allows60Minutes,
    bool allows90Minutes,
    std::string& error, const std::string& facilityId
) const {
    if (requesterOwnerId.empty() || !DateTime::isValidTime(openTime) ||
        !DateTime::isValidTime(closeTime) ||
        DateTime::compareTime(openTime, closeTime) >= 0 ||
        (!allows60Minutes && !allows90Minutes) ||
        AvailabilityService::minutes(closeTime) - AvailabilityService::minutes(openTime) <
            (allows90Minutes ? 90 : 60)) {
        error = "Giờ mở cửa hoặc đóng cửa không hợp lệ.";
        return false;
    }
    LinkedList<VenueFacilityRecord> facilities;
    if (!repository_.loadFacilities(facilities, error)) return false;
    const auto target = facilityId.empty() ? requesterOwnerId : facilityId;
    bool ownerExists = false;
    for (auto* node = facilities.get_head(); node != nullptr; node = node->next)
        ownerExists = ownerExists || (node->data.ownerId == requesterOwnerId && node->data.facilityKey() == target);
    if (!ownerExists) {
        error = "Không có quyền thay đổi giờ hoạt động của cơ sở này.";
        return false;
    }
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenueBookingRecord> bookings;
    LinkedList<Tournament> tournaments;
    if (!repository_.loadFields(fields, error) || !repository_.loadBookings(bookings, error) ||
        !repository_.loadTournaments(tournaments, error)) return false;
    const auto belongs = [&](const std::string& id) {
        return fields.findIf([&](const VenueFieldRecord& f){
            return f.fieldId == id && f.ownerId == requesterOwnerId && f.facilityKey() == target;
        }) != nullptr;
    };
    for (auto* n = bookings.get_head(); n; n = n->next) {
        const auto& b = n->data;
        if (belongs(b.fieldId) && Booking::textToStatus(b.status)!=BookingStatus::NO_SHOW && !VenueRules::isCancelled(b.status) &&
            Booking::textToStatus(b.status) != BookingStatus::COMPLETED && !DateTime::isPastDate(b.date) &&
            (b.startTime < openTime || b.endTime > closeTime ||
             (AvailabilityService::minutes(b.startTime) - AvailabilityService::minutes(openTime)) % 30 != 0 ||
             (b.durationMinutes == 60 && !allows60Minutes) || (b.durationMinutes == 90 && !allows90Minutes))) {
            error = "Giờ mới xung đột với lượt đặt chưa hoàn thành."; return false;
        }
    }
    for (auto* n = tournaments.get_head(); n; n = n->next) {
        const auto& t = n->data;
        if (!belongs(t.getRequestedFieldId()) || !t.isApproved() || DateTime::isPastDate(t.getEndDate())) continue;
        int start = 0, end = 0;
        if (!AvailabilityService::parseInterval(t.getTimeSlot(), start, end) ||
            start < AvailabilityService::minutes(openTime) || end > AvailabilityService::minutes(closeTime)) {
            error = "Giờ mới xung đột với giải đấu đã duyệt."; return false;
        }
    }
    auto* facility = facilities.findIf([&](const auto& f){return f.facilityKey()==target;});
    facility->openTime=openTime; facility->closeTime=closeTime;
    facility->allows60Minutes=allows60Minutes; facility->allows90Minutes=allows90Minutes;
    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadPrices(prices,error)) return false;
    for (int size : {5,7,11}) for (int duration : {60,90}) {
        for (int start=AvailabilityService::minutes(openTime);
             start+duration<=AvailabilityService::minutes(closeTime);start+=30) {
            auto time=DateTime::formatMinutes(start);
            long long amount=0;
            if (VenueRules::findPrice(prices,target,size,duration,time,amount)) continue;
            const auto* base=prices.findIf([&](const auto& p){return p.facilityKey()==target &&
                p.fieldSize==size && p.durationMinutes==duration;});
            amount=base?base->priceVnd:static_cast<long long>(size)*40000*duration/60;
            prices.push_back({requesterOwnerId,size,duration,time,amount,target});
        }
    }
    return repository_.commitFacilityCreation(facilities,fields,prices,error);
}
bool VenueService::createField(
    const std::string& requesterOwnerId,
    const VenueFieldRecord& field,
    std::string& error
) const {
    if (requesterOwnerId.empty() || field.ownerId != requesterOwnerId ||
        field.fieldId.empty() || field.name.empty() ||
        !VenueRules::isValidFieldSize(field.size) ||
        field.status < 0 || field.status > 2) {
        error = "Thông tin sân không hợp lệ hoặc không thuộc chủ sân đang đăng nhập.";
        return false;
    }
    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenueFieldRecord> fields;
    if (!repository_.loadFacilities(facilities, error) ||
        !repository_.loadFields(fields, error)) {
        return false;
    }
    bool ownerExists = false;
    for (auto* node = facilities.get_head(); node != nullptr; node = node->next) {
        ownerExists = ownerExists || (node->data.ownerId == requesterOwnerId && node->data.facilityKey() == field.facilityKey() && node->data.active);
    }
    for (auto* node = fields.get_head(); node != nullptr; node = node->next) {
        if (node->data.fieldId == field.fieldId) {
            error = "Mã sân đã tồn tại trên toàn hệ thống.";
            return false;
        }
    }
    if (!ownerExists) {
        error = "Không tìm thấy chủ sân.";
        return false;
    }
    LinkedList<std::string> used; if (!repository_.loadUsedFieldIds(used,error)) return false;
    if (used.findIf([&](const auto& id){return id==field.fieldId;})) {error="Mã sân đã từng được cấp.";return false;}
    fields.push_back(field);
    LinkedList<VenuePriceRecord> prices;
    if(!repository_.loadPrices(prices,error))return false;
    return repository_.commitFacilityCreation(facilities,fields,prices,error);
}
bool VenueService::updateField(
    const std::string& requesterOwnerId,
    const VenueFieldRecord& field,
    std::string& error
) const {
    LinkedList<VenueFieldRecord> fields;
    if (!repository_.loadFields(fields, error)) return false;
    VenueFieldRecord* current = fields.findIf(
        [&field](const VenueFieldRecord& record) {
            return record.fieldId == field.fieldId;
        });
    if (current != nullptr) {
        if (current->ownerId != requesterOwnerId ||
            field.ownerId != requesterOwnerId) {
            error = "Không có quyền sửa sân của chủ sân khác.";
            return false;
        }
        if (field.name.empty() || !VenueRules::isValidFieldSize(field.size) ||
            field.status < 0 || field.status > 2) {
            error = "Thông tin sân không hợp lệ.";
            return false;
        }
        if ((current->status == 0 && field.status != 0) || current->size != field.size) {
            LinkedList<VenueBookingRecord> bookings;
            LinkedList<Tournament> tournaments;
            if (!repository_.loadBookings(bookings, error) || !repository_.loadTournaments(tournaments, error)) return false;
            for (auto* n = bookings.get_head(); n; n = n->next) {
                const auto& b = n->data;
                if (b.fieldId == field.fieldId && Booking::textToStatus(b.status)!=BookingStatus::NO_SHOW && !VenueRules::isCancelled(b.status) &&
                    Booking::textToStatus(b.status) != BookingStatus::COMPLETED &&
                    !DateTime::isPastDate(b.date)) { error = "Sân còn lượt đặt chưa hoàn thành."; return false; }
            }
            for (auto* n = tournaments.get_head(); n; n = n->next) {
                const auto& t = n->data;
                if (t.getRequestedFieldId() == field.fieldId && t.isApproved() &&
                    !DateTime::isPastDate(t.getEndDate())) { error = "Sân còn giải đấu đã duyệt."; return false; }
            }
        }
        if (!field.facilityId.empty() && field.facilityKey() != current->facilityKey()) {
            error = "Không thể chuyển sân sang cơ sở khác."; return false;
        }
        const auto originalFacility = current->facilityKey();
        *current = field;
        current->facilityId = originalFacility;
        return repository_.saveFields(fields, error);
    }
    error = "Không tìm thấy sân cần cập nhật.";
    return false;
}
bool VenueService::deleteField(
    const std::string& requesterOwnerId,
    const std::string& fieldId,
    std::string& error
) const {
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenueBookingRecord> bookings;
    if (!repository_.loadFields(fields, error) ||
        !repository_.loadBookings(bookings, error)) {
        return false;
    }
    bool found = false;
    for (auto* node = fields.get_head(); node != nullptr; node = node->next) {
        if (node->data.fieldId != fieldId) continue;
        if (node->data.ownerId != requesterOwnerId) {
            error = "Không có quyền xóa sân của chủ sân khác.";
            return false;
        }
        found = true;
        break;
    }
    if (!found) {
        error = "Không tìm thấy sân cần xóa.";
        return false;
    }
    for (auto* node = bookings.get_head(); node != nullptr; node = node->next) {
        if (node->data.fieldId == fieldId) {
            error = "Không thể xóa sân đã có dữ liệu đặt chỗ; hãy chuyển sang ngừng hoạt động.";
            return false;
        }
    }
    LinkedList<Tournament> tournaments;
    if (!repository_.loadTournaments(tournaments, error)) return false;
    for (auto* n = tournaments.get_head(); n; n = n->next) {
        if (n->data.getRequestedFieldId() == fieldId) { error = "Sân đã có lịch sử giải đấu; hãy ngừng hoạt động."; return false; }
    }
    bool hasReview = false;
    if (!repository_.hasFieldReview(fieldId, hasReview, error)) return false;
    if (hasReview) { error = "Sân đã có lịch sử đánh giá; hãy ngừng hoạt động."; return false; }
    fields.removeIf([&fieldId](const VenueFieldRecord& field) {
        return field.fieldId == fieldId;
    });
    return repository_.saveFields(fields, error);
}

// LÝ DO CHỌN: sinh mã sân trên toàn hệ thống; mã không phụ thuộc tên cơ sở.
namespace {
bool appendFacilityFields(const VenueRepository& repo, LinkedList<VenueFieldRecord>& fields,
                          const VenueFacilityRecord& facility, int size, int count,
                          const std::string& rules, LinkedList<std::string>& ids,
                          std::string& error) {
    if (!VenueRules::isValidFieldSize(size) || count < 0 || count > 100) {
        error = "Số lượng mỗi loại sân phải từ 0 đến 100."; return false;
    }
    IdGenerator gen("S" + std::to_string(size) + "-", 2);
    LinkedList<std::string> used; if (!repo.loadUsedFieldIds(used,error)) return false;
    for (auto* n=used.get_head();n;n=n->next) gen.observe(n->data);
    for (auto* n = fields.get_head(); n; n = n->next) gen.observe(n->data.fieldId);
    for (int i = 0; i < count; ++i) {
        const auto id = gen.next();
        fields.push_back({id, facility.ownerId, "Sân " + id, size, 0, rules, facility.facilityKey()});
        ids.push_back(id);
    }
    return true;
}
}

bool VenueService::createFacility(const std::string& owner, VenueFacilityRecord facility,
                                  const int (&counts)[3], const long long (&rates)[3],
                                  const std::string& rules, std::string& outId,
                                  LinkedList<std::string>& outFields, std::string& error) const {
    outId.clear(); outFields.clear();
    const int opening = AvailabilityService::minutes(facility.openTime);
    const int closing = AvailabilityService::minutes(facility.closeTime);
    if (owner.empty() || facility.name.find_first_not_of(" \t\r\n") == std::string::npos ||
        facility.address.find_first_not_of(" \t\r\n") == std::string::npos ||
        facility.phone.size() < 9 || facility.phone.size() > 15 ||
        !std::all_of(facility.phone.begin(), facility.phone.end(), [](char c){ return c >= '0' && c <= '9'; }) ||
        facility.name.find_first_of("|\r\n") != std::string::npos ||
        facility.address.find_first_of("|\r\n") != std::string::npos || opening < 0 || closing <= opening ||
        (!facility.allows60Minutes && !facility.allows90Minutes) ||
        closing - opening < (facility.allows90Minutes ? 90 : 60)) {
        error = "Tên, địa chỉ, liên hệ hoặc giờ hoạt động chưa hợp lệ."; return false;
    }
    int total = 0;
    for (int i = 0; i < 3; ++i) {
        if (counts[i] < 0 || counts[i] > 100 || rates[i] <= 0 || rates[i] > 100000000) {
            error = "Số lượng hoặc giá thuê không hợp lệ."; return false;
        }
        total += counts[i];
    }
    if (total == 0) { error = "Cần ít nhất một sân."; return false; }
    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenueFieldRecord> oldFields;
    LinkedList<VenuePriceRecord> oldPrices;
    if (!repository_.loadFacilities(facilities, error) ||
        !repository_.loadFields(oldFields, error) || !repository_.loadPrices(oldPrices, error)) return false;
    if (!facilities.findIf([&](const VenueFacilityRecord& f){ return f.ownerId == owner; })) {
        error = "Không xác định được chủ sân."; return false;
    }
    IdGenerator gen("CS-", 6);
    for (auto* n = facilities.get_head(); n; n = n->next) gen.observe(n->data.facilityKey());
    facility.facilityId = gen.next(); facility.ownerId = owner; facility.active = true;
    LinkedList<VenueFieldRecord> fields = oldFields;
    LinkedList<VenuePriceRecord> prices = oldPrices;
    LinkedList<std::string> ids;
    const int sizes[] = {5, 7, 11};
    for (int i = 0; i < 3; ++i) {
        if (!appendFacilityFields(repository_, fields, facility, sizes[i], counts[i], rules, ids, error)) return false;
        // LÝ DO CHỌN: giá cơ sở được khai báo ngay cả cho loại sân thêm sau này.
        for (int duration : {60, 90})
            for (int start = opening; start + duration <= closing; start += 30)
                prices.push_back({owner, sizes[i], duration, DateTime::formatMinutes(start),
                                  rates[i] * duration / 60, facility.facilityId});
    }
    facilities.push_back(facility);
    if (!repository_.commitFacilityCreation(facilities, fields, prices, error)) return false;
    outId = facility.facilityId; outFields = std::move(ids);
    return true;
}

bool VenueService::addFields(const std::string& owner, const std::string& facilityId,
                            int size, int count, const std::string& rules,
                            LinkedList<std::string>& outFields, std::string& error) const {
    outFields.clear();
    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenueFieldRecord> fields;
    if (!repository_.loadFacilities(facilities, error) || !repository_.loadFields(fields, error)) return false;
    const auto* f = facilities.findIf([&](const VenueFacilityRecord& r){
        return r.facilityKey() == facilityId && r.ownerId == owner && r.active;
    });
    if (!f || count <= 0) { error = "Cơ sở không hoạt động, không thuộc quyền quản lý hoặc số sân không hợp lệ."; return false; }
    LinkedList<std::string> ids;
    if (!appendFacilityFields(repository_, fields, *f, size, count, rules, ids, error)) return false;
    if (!repository_.saveFields(fields, error)) return false;
    outFields = std::move(ids);
    return true;
}

bool VenueService::setFacilityActive(const std::string& owner, const std::string& facilityId,
                                    bool active, std::string& error) const {
    LinkedList<VenueFacilityRecord> facilities;
    if (!repository_.loadFacilities(facilities, error)) return false;
    auto* facility = facilities.findIf([&](const VenueFacilityRecord& r){
        return r.facilityKey() == facilityId && r.ownerId == owner;
    });
    if (!facility) { error = "Không có quyền quản lý cơ sở."; return false; }
    if (!active) {
        LinkedList<VenueFieldRecord> fields;
        LinkedList<VenueBookingRecord> bookings;
        LinkedList<Tournament> tournaments;
        if (!repository_.loadFields(fields, error) || !repository_.loadBookings(bookings, error) ||
            !repository_.loadTournaments(tournaments, error)) return false;
        const auto belongs = [&](const std::string& fieldId) {
            return fields.findIf([&](const VenueFieldRecord& f){
                return f.fieldId == fieldId && f.ownerId == owner && f.facilityKey() == facilityId;
            }) != nullptr;
        };
        for (auto* n = bookings.get_head(); n; n = n->next)
            if (belongs(n->data.fieldId) && Booking::textToStatus(n->data.status)!=BookingStatus::NO_SHOW && !VenueRules::isCancelled(n->data.status) &&
                Booking::textToStatus(n->data.status) != BookingStatus::COMPLETED &&
                !DateTime::isPastDate(n->data.date)) {
                error = "Cơ sở còn lượt đặt chưa hoàn thành. Hãy xử lý lịch trước."; return false;
            }
        for (auto* n = tournaments.get_head(); n; n = n->next)
            if (belongs(n->data.getRequestedFieldId()) && (n->data.isApproved() || n->data.effectiveStatus()==TournamentStatus::REQUESTED) &&
                !DateTime::isPastDate(n->data.getEndDate())) {
                error = "Cơ sở còn giải đấu chưa xử lý."; return false;
            }
    }
    facility->active = active;
    return repository_.saveFacilities(facilities, error);
}

bool VenueService::setPrices(const std::string& owner, const std::string& facility,
                            const LinkedList<VenuePriceRecord>& changes, std::string& error) const {
    return pricing_service_.setPrices(owner,facility,changes,error);
}
