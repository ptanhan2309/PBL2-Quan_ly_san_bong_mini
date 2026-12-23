#include "Service/VenueService.h"
#include "Booking/Booking.h"
#include "Core/DateTime.h"
#include "Service/VenueRules.h"

bool VenueService::setFieldPrice(
    const std::string& requesterOwnerId,
    int fieldSize,
    int durationMinutes,
    const std::string& startTime,
    long long priceVnd,
    std::string& error,
    bool allStarts
) const {
    return pricing_service_.setFieldPrice(
        requesterOwnerId, fieldSize, durationMinutes, startTime, priceVnd,
        error, allStarts
    );
}
bool VenueService::updateFacilityHours(
    const std::string& requesterOwnerId,
    const std::string& openTime,
    const std::string& closeTime,
    bool allows60Minutes,
    bool allows90Minutes,
    std::string& error
) const {
    if (requesterOwnerId.empty() || !DateTime::isValidTime(openTime) ||
        !DateTime::isValidTime(closeTime) ||
        DateTime::compareTime(openTime, closeTime) >= 0 ||
        (!allows60Minutes && !allows90Minutes)) {
        error = "Giờ mở cửa hoặc đóng cửa không hợp lệ.";
        return false;
    }
    LinkedList<VenueFacilityRecord> facilities;
    if (!repository_.loadFacilities(facilities, error)) return false;
    bool ownerExists = false;
    for (auto* node = facilities.get_head(); node != nullptr; node = node->next) {
        ownerExists = ownerExists || node->data.ownerId == requesterOwnerId;
    }
    if (!ownerExists) {
        error = "Không có quyền thay đổi giờ hoạt động của cơ sở này.";
        return false;
    }
    return repository_.updateFacilityHours(
        requesterOwnerId, openTime, closeTime, allows60Minutes,
        allows90Minutes, error
    );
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
        ownerExists = ownerExists || node->data.ownerId == requesterOwnerId;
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
    fields.push_back(field);
    return repository_.saveFields(fields, error) &&
           repository_.seedIfNeeded(error);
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
        if (current->status == 0 && field.status != 0) {
            LinkedList<VenueBookingRecord> bookings;
            LinkedList<Tournament> tournaments;
            if (!repository_.loadBookings(bookings, error) || !repository_.loadTournaments(tournaments, error)) return false;
            for (auto* n = bookings.get_head(); n; n = n->next) {
                const auto& b = n->data;
                if (b.fieldId == field.fieldId && !VenueRules::isCancelled(b.status) &&
                    Booking::textToStatus(b.status) != BookingStatus::COMPLETED &&
                    !DateTime::isPastDate(b.date)) { error = "Field has active bookings"; return false; }
            }
            for (auto* n = tournaments.get_head(); n; n = n->next) {
                const auto& t = n->data;
                if (t.getRequestedFieldId() == field.fieldId && t.isApproved() &&
                    !DateTime::isPastDate(t.getEndDate())) { error = "Field has active tournaments"; return false; }
            }
        }
        *current = field;
        return repository_.saveFields(fields, error) &&
               repository_.seedIfNeeded(error);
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
        if (n->data.getRequestedFieldId() == fieldId) { error = "Field is referenced by a tournament"; return false; }
    }
    fields.removeIf([&fieldId](const VenueFieldRecord& field) {
        return field.fieldId == fieldId;
    });
    return repository_.saveFields(fields, error);
}
