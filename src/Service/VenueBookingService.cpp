#include "Service/VenueService.h"
#include "Booking/Booking.h"
#include "Repository/BookingRepository.h"
#include "Core/DateTime.h"
#include "Core/IdGenerator.h"
#include "Service/AvailabilityService.h"
#include "Service/VenueRules.h"

bool VenueService::createBooking(
    const VenueBookingRequest& request,
    std::string& bookingId,
    std::string& error
) const {
    bookingId.clear();
    LinkedList<VenueBookingRequest> requests; requests.push_back(request);
    LinkedList<std::string> ids;
    if (!createBookings(requests, ids, error)) return false;
    bookingId = ids.get_head()->data;
    return true;
}
bool VenueService::createBookings(const LinkedList<VenueBookingRequest>& requests,
                                  LinkedList<std::string>& ids, std::string& error) const {
    ids.clear(); error.clear();
    if (requests.isEmpty()) { error = u8"Chưa có yêu cầu đặt sân."; return false; }
    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenuePriceRecord> prices;
    LinkedList<VenueBookingRecord> bookings;
    if (!repository_.loadFacilities(facilities, error) || !repository_.loadFields(fields, error) ||
        !repository_.loadPrices(prices, error) ||
        !repository_.loadBookings(bookings, error)) return false;
    LinkedList<std::string> staged;
    for (auto* n = requests.get_head(); n; n = n->next) {
        std::string id;
        if (!prepareBooking(n->data, facilities, fields, prices, bookings, id, error)) return false;
        staged.push_back(id);
    }
    // No persisted writes until EVERY request is valid.
    if (!repository_.saveBookings(bookings, error)) return false;
    ids = std::move(staged);
    return true;
}
bool VenueService::prepareBooking(const VenueBookingRequest& request,
                                  const LinkedList<VenueFacilityRecord>& facilities,
                                  const LinkedList<VenueFieldRecord>& fields,
                                  const LinkedList<VenuePriceRecord>& prices,
                                  LinkedList<VenueBookingRecord>& bookings,
                                  std::string& bookingId, std::string& error) const {
    error.clear();
    if (request.customerId.empty() || request.customerPhone.empty() ||
        !VenueRules::isValidDuration(request.durationMinutes) ||
        DateTime::toIsoDate(request.date).empty()) {
        error = "Thông tin khách, ngày hoặc thời lượng đặt sân không hợp lệ.";
        return false;
    }
    const std::string date = DateTime::toIsoDate(request.date);
    if (DateTime::isPastDate(date)) {
        error = "Không thể đặt sân vào ngày trong quá khứ.";
        return false;
    }
    IdGenerator idGenerator("BK-", 6);
    bool bookingIdExists = false;
    for (auto* node = bookings.get_head(); node != nullptr; node = node->next) {
        idGenerator.observe(node->data.bookingId);
        if (!request.bookingId.empty() &&
            node->data.bookingId == request.bookingId) {
            bookingIdExists = true;
        }
    }
    const VenueFieldRecord* field = nullptr;
    for (auto* node = fields.get_head(); node != nullptr; node = node->next) {
        if (node->data.fieldId == request.fieldId) {
            field = &node->data;
        }
    }
    if (field == nullptr || field->status != 0) {
        error = "Không tìm thấy sân đang nhận đặt chỗ.";
        return false;
    }
    const VenueFacilityRecord* facility = nullptr;
    for (auto* node = facilities.get_head(); node != nullptr; node = node->next) {
        if (node->data.facilityKey() == field->facilityKey() && node->data.ownerId == field->ownerId) {
            facility = &node->data;
        }
    }
    if (facility == nullptr || !facility->active) {
        error = "Không tìm thấy cơ sở của sân.";
        return false;
    }
    if ((request.durationMinutes == 60 && !facility->allows60Minutes) ||
        (request.durationMinutes == 90 && !facility->allows90Minutes)) {
        error = "Cơ sở không hỗ trợ thời lượng ca đã chọn.";
        return false;
    }
    const int start = AvailabilityService::minutes(request.startTime);
    const int opening = AvailabilityService::minutes(facility->openTime);
    const int closing = AvailabilityService::minutes(facility->closeTime);
    if (opening < 0 || closing <= opening || start < opening || start + request.durationMinutes > closing || (start - opening) % 30 != 0) {
        error = "Khung giờ nằm ngoài giờ hoạt động của cơ sở.";
        return false;
    }
    if (date == DateTime::today() &&
        start <= AvailabilityService::minutes(DateTime::nowTime())) {
        error = "Khung giờ đã qua hoặc đang diễn ra hôm nay.";
        return false;
    }
    long long priceVnd = 0;
    if (!VenueRules::findPrice(prices, field->facilityKey(), field->size,
                               request.durationMinutes, request.startTime,
                               priceVnd)) {
        error = "Cơ sở chưa cấu hình giá cho ca đã chọn.";
        return false;
    }
    if (request.expectedPriceVnd >= 0 && request.expectedPriceVnd != priceVnd) {
        error = "Giá thuê đã thay đổi. Vui lòng kiểm tra và xác nhận lại."; return false;
    }
    std::string conflict;
    bool hasConflict = false;
    if (!repository_.checkScheduleConflict(
            request.fieldId, date, start,
            start + request.durationMinutes, hasConflict, conflict, error)) {
        return false;
    }
    if (hasConflict) {
        error = "Khung giờ đã được giữ chỗ: " + conflict; return false;
    }

    if (!request.bookingId.empty()) {
        if (bookingIdExists) {
            error = "Mã đơn đặt sân đã tồn tại.";
            return false;
        }
        bookingId = request.bookingId;
    } else {
        bookingId = idGenerator.next();
    }
    Booking booking(bookingId, request.customerId, field->fieldId, date,
                    BookingStatus::CONFIRMED, field->ownerId, request.customerName, request.customerPhone);
    booking.addDetail(BookingDetail(bookingId, request.startTime,
                                    DateTime::formatMinutes(start + request.durationMinutes),
                                    request.durationMinutes, priceVnd));
    bookings.push_back(BookingRepository::toRecord(booking));
    return true;
}
