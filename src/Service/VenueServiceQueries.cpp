#include "Service/VenueService.h"
#include "Core/AVLTree.h"
#include "Core/DateTime.h"
#include "Service/AvailabilityService.h"
#include "Service/VenueRules.h"

int VenueService::getFacilitySlotDuration(const std::string& facilityId, std::string& error) const {
    LinkedList<VenueFacilityRecord> facilities;
    if (!getFacilities(facilities, error)) return 0;
    for (auto* n = facilities.get_head(); n != nullptr; n = n->next) {
        if (n->data.facilityKey() == facilityId) {
            return n->data.allows90Minutes ? 90 : (n->data.allows60Minutes ? 60 : 0);
        }
    }
    return 0;
}
bool VenueService::getFacilitySlots(const std::string& facilityId,
                                    LinkedList<VenueSlotRecord>& outSlots,
                                    std::string& error, int duration) const {
    outSlots.clear();
    LinkedList<VenueFacilityRecord> facilities;
    if (!getFacilities(facilities, error)) return false;

    std::string openTime, closeTime;
    int dur = 0;
    for (auto* n = facilities.get_head(); n != nullptr; n = n->next) {
        if (n->data.facilityKey() == facilityId) {
            openTime = n->data.openTime;
            closeTime = n->data.closeTime;
            dur = duration == 0 ? (n->data.allows90Minutes ? 90 : (n->data.allows60Minutes ? 60 : 0)) : duration;
            if ((dur == 60 && !n->data.allows60Minutes) || (dur == 90 && !n->data.allows90Minutes) ||
                (dur != 60 && dur != 90)) dur = 0;
            break;
        }
    }
    if (dur == 0) return true;

    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadPrices(prices, error)) return false;

    const int op = AvailabilityService::minutes(openTime);
    const int cl = AvailabilityService::minutes(closeTime);
    // LÝ DO CHỌN: Khử trùng giờ và duyệt theo thứ tự khóa; chèn O(log n), xuất O(n).
    AVLTree<std::string, bool> starts;
    for (auto* n = prices.get_head(); n != nullptr; n = n->next) {
        if (n->data.facilityKey() != facilityId || n->data.durationMinutes != dur) continue;
        int s = AvailabilityService::minutes(n->data.startTime);
        if (s >= op && s + dur <= cl && (s-op)%30 == 0) starts.insert(n->data.startTime, true);
    }
    starts.forEachInOrder(
        [&outSlots, dur](const AVLTree<std::string, bool>::Entry& item) {
            int s = AvailabilityService::minutes(item.key);
            VenueSlotRecord rec;
            rec.startTime = item.key;
            rec.endTime = DateTime::formatMinutes(s + dur);
            rec.available = true;
            outSlots.push_back(rec);
        });
    return true;
}
bool VenueService::getMatrixPrice(const std::string& facilityId, int fieldSize,
                                  int durationMinutes, const std::string& startTime,
                                  long long& outPrice, std::string& error) const {
    return pricing_service_.getMatrixPrice(
        facilityId, fieldSize, durationMinutes, startTime, outPrice, error
    );
}
bool VenueService::getPriceMatrix(
    LinkedList<VenuePriceRecord>& prices,
    std::string& error
) const {
    return pricing_service_.getPriceMatrix(prices, error);
}
bool VenueService::loadFieldImages(
    LinkedList<VenueFieldImageRecord>& records,
    std::string& error
) const {
    return repository_.loadFieldImages(records, error);
}
bool VenueService::saveFieldImages(
    const LinkedList<VenueFieldImageRecord>& records,
    std::string& error
) const {
    return repository_.saveFieldImages(records, error);
}
bool VenueService::getFacilities(
    LinkedList<VenueFacilityRecord>& facilities,
    std::string& error
) const {
    return repository_.loadFacilities(facilities, error);
}
bool VenueService::getLowestPrice(
    const std::string& facilityId,
    long long& priceVnd,
    std::string& error
) const {
    return pricing_service_.getLowestPrice(facilityId, priceVnd, error);
}
bool VenueService::getFields(
    const std::string& facilityId,
    int fieldSize,
    bool includeUnavailable,
    LinkedList<VenueFieldRecord>& fields,
    std::string& error
) const {
    LinkedList<VenueFieldRecord> allFields;
    LinkedList<VenueFacilityRecord> facilities;
    if (!repository_.loadFields(allFields, error) ||
        !repository_.loadFacilities(facilities, error)) {
        return false;
    }
    const auto* facility = facilities.findIf([&](const VenueFacilityRecord& f){ return f.facilityKey() == facilityId; });
    bool ownerExists = facility != nullptr;
    if (!ownerExists) {
        error = "Không tìm thấy cơ sở của chủ sân.";
        return false;
    }

    fields.clear();
    if (!includeUnavailable && !facility->active) return true;
    for (auto* node = allFields.get_head(); node != nullptr; node = node->next) {
        const VenueFieldRecord& field = node->data;
        if (field.facilityKey() == facilityId && field.ownerId == facility->ownerId &&
            (fieldSize == 0 || field.size == fieldSize) &&
            (includeUnavailable || field.status == 0)) {
            fields.push_back(field);
        }
    }
    return true;
}
bool VenueService::getSlots(
    const std::string& fieldId,
    const std::string& date,
    int durationMinutes,
    LinkedList<VenueSlotRecord>& slots,
    std::string& error,
    bool allowPastDate
) const {
    error.clear();
    slots.clear();
    if (!VenueRules::isValidDuration(durationMinutes) ||
        DateTime::toIsoDate(date).empty()) {
        error = "Ngày hoặc thời lượng ca không hợp lệ.";
        return false;
    }
    const std::string isoDate = DateTime::toIsoDate(date);
    if (!allowPastDate && DateTime::isPastDate(isoDate)) {
        error = "Không thể xem khung giờ của ngày trong quá khứ.";
        return false;
    }

    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadFacilities(facilities, error) ||
        !repository_.loadFields(fields, error) ||
        !repository_.loadPrices(prices, error)) {
        return false;
    }

    const VenueFieldRecord* field = nullptr;
    for (auto* node = fields.get_head(); node != nullptr; node = node->next) {
        if (node->data.fieldId == fieldId) {
            field = &node->data;
        }
    }
    if (field == nullptr) {
        error = "Không tìm thấy sân cần xem lịch.";
        return false;
    }
    if (field->status != 0) {
        error = "Sân hiện không nhận đặt chỗ.";
        return false;
    }
    const VenueFacilityRecord* facility = nullptr;
    for (auto* node = facilities.get_head(); node != nullptr; node = node->next) {
        if (node->data.facilityKey() == field->facilityKey() && node->data.ownerId == field->ownerId) {
            facility = &node->data;
        }
    }
    if (facility == nullptr || (!facility->active && !allowPastDate)) {
        error = "Không tìm thấy thông tin cơ sở của sân.";
        return false;
    }
    if ((durationMinutes == 60 && !facility->allows60Minutes) ||
        (durationMinutes == 90 && !facility->allows90Minutes)) {
        error = "Cơ sở không hỗ trợ thời lượng ca đã chọn.";
        return false;
    }

    const int opening = AvailabilityService::minutes(facility->openTime);
    const int closing = AvailabilityService::minutes(facility->closeTime);
    if (opening < 0 || closing <= opening) {
        error = "Giờ hoạt động của cơ sở không hợp lệ.";
        return false;
    }
    bool ignoredConflict = false;
    std::string ignoredConflictId;
    if (!repository_.checkScheduleConflict(
            fieldId, isoDate, opening, closing, ignoredConflict,
            ignoredConflictId, error)) {
        return false;
    }
    for (int start = opening; start + durationMinutes <= closing; start += 30) {
        VenueSlotRecord slot;
        slot.startTime = DateTime::formatMinutes(start);
        slot.endTime = DateTime::formatMinutes(start + durationMinutes);
        if (!VenueRules::findPrice(prices, field->facilityKey(), field->size,
                                   durationMinutes, slot.startTime,
                                   slot.priceVnd)) {
            continue;
        }
        slot.past = DateTime::isPastSlot(date, slot.startTime);
        slot.available = facility->active && !slot.past;
        bool conflict = false;
        if (!repository_.checkScheduleConflict(
                fieldId, isoDate, start,
                start + durationMinutes, conflict, slot.bookingId, error)) {
            return false;
        }
        if (conflict)
            slot.available = false;
        slots.push_back(slot);
    }
    return true;
}
