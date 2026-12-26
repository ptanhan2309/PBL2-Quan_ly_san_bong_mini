#include "Service/BookingService.h"
#include "Service/CustomerService.h"

#include "Booking/Booking.h"
#include "Booking/BookingDetail.h"
#include "Account/Customer.h"
#include "Core/DateTime.h"
#include "Core/HashTable.h"
#include "Repository/BookingRepository.h"
#include "Service/VenueService.h"

namespace {

bool validateBookingCustomer(
    CustomerService& customerService,
    const VenueBookingRequest& request,
    std::string& error
) {
    Customer customer;
    if (!customerService.findCustomer(request.customerId, customer, error)) {
        return false;
    }
    if (customer.get_phone_number() != request.customerPhone ||
        (!request.customerName.empty() &&
         customer.get_name() != request.customerName)) {
        error = "Thông tin người đặt không khớp tài khoản đang đăng nhập.";
        return false;
    }
    return true;
}

}  // Kết thúc không gian tên ẩn danh

BookingService::BookingService(BookingRepository& bookingRepository,
                               CustomerService& customerService,
                               VenueService& venueService)
    : booking_repository_(bookingRepository),
      customer_service_(customerService),
      venue_service_(venueService) {}

bool BookingService::createBooking(const Booking& booking,
                                   std::string& error) {
    const LinkedList<BookingDetail>& details = booking.getDetails();
    const auto* detail = details.get_head();
    if (detail == nullptr || detail->next != nullptr) {
        error = "Chỉ hỗ trợ đặt đúng một khung giờ cho mỗi đơn.";
        return false;
    }
    Customer customer;
    if (!customer_service_.findCustomer(booking.getCustomerId(), customer, error)) {
        return false;
    }
    VenueBookingRequest request;
    request.bookingId = booking.getBookingId();
    request.customerId = booking.getCustomerId();
    request.customerName = customer.get_name();
    request.customerPhone = customer.get_phone_number();
    request.fieldId = booking.getFieldId();
    request.date = booking.getDate();
    request.startTime = detail->data.getStartTime();
    request.durationMinutes = detail->data.getDurationMinutes();
    std::string createdBookingId;
    return createBooking(request, createdBookingId, error);
}

bool BookingService::createBooking(const VenueBookingRequest& request,
                                   std::string& bookingId,
                                   std::string& error) {
    if (!validateBookingCustomer(customer_service_, request, error)) return false;
    return venue_service_.createBooking(request, bookingId, error);
}

bool BookingService::createBookings(
    const LinkedList<VenueBookingRequest>& requests,
    LinkedList<std::string>& bookingIds,
    std::string& error
) {
    bookingIds.clear();
    if (requests.isEmpty()) {
        error = "Chọn ít nhất một khung giờ trước khi xác nhận.";
        return false;
    }

    const VenueBookingRequest& first = requests.get_head()->data;
    if (!validateBookingCustomer(customer_service_, first, error)) return false;

    // 1. Kiểm tra tính hợp lệ cơ bản của chuỗi ca liên tiếp
    int previousEnd = -1;
    for (auto* node = requests.get_head(); node != nullptr; node = node->next) {
        const VenueBookingRequest& request = node->data;
        if (request.fieldId != first.fieldId ||
            DateTime::toIsoDate(request.date) != DateTime::toIsoDate(first.date) ||
            request.customerId != first.customerId ||
            request.customerName != first.customerName ||
            request.customerPhone != first.customerPhone ||
            request.durationMinutes != first.durationMinutes ||
            !DateTime::isValidTime(request.startTime)) {
            error = "Các ca phải thuộc cùng sân, ngày, khách và thời lượng.";
            return false;
        }
        const int start = std::stoi(request.startTime.substr(0, 2)) * 60 +
                          std::stoi(request.startTime.substr(3, 2));
        if (previousEnd >= 0 && start != previousEnd) {
            error = "Chỉ có thể đặt các ca liên tiếp trên cùng sân và ngày.";
            return false;
        }
        previousEnd = start + request.durationMinutes;
    }

    // Validate and stage the complete batch, then persist a single snapshot.
    return venue_service_.createBookings(requests, bookingIds, error);
}

bool BookingService::cancelBooking(const std::string& bookingId,
                                   const std::string& customerId,
                                   std::string& error) {
    LinkedList<VenueBookingRecord> bookings;
    if (!booking_repository_.loadAll(bookings, error)) return false;
    const LinkedList<VenueBookingRecord> originalBookings = bookings;
    VenueBookingRecord* booking = bookings.findIf(
        [&bookingId](const VenueBookingRecord& record) {
            return record.bookingId == bookingId;
        });
    if (booking != nullptr) {

        Booking domainBooking = BookingRepository::toDomain(*booking);
        if (customerId.empty() || booking->customerId.empty()) {
            error = u8"Không xác định được người sở hữu đơn đặt sân.";
            return false;
        }
        if (!domainBooking.cancel(customerId, error)) return false;
        if (DateTime::toIsoDate(booking->date).empty() ||
            !DateTime::isValidTime(booking->startTime)) {
            error = u8"Không thể xác định thời điểm bắt đầu ca đặt sân.";
            return false;
        }
        if (DateTime::isPastSlot(booking->date, booking->startTime)) {
            error = u8"Ca đặt sân đã bắt đầu hoặc đã qua, không thể hủy.";
            return false;
        }
        *booking = BookingRepository::toRecord(domainBooking);
        if (!booking_repository_.saveAll(bookings, error)) return false;

        std::string custErr;
        if (!customer_service_.recordCancellation(
                booking->customerId, booking->bookingId, custErr)) {
            error = "Không thể cập nhật lịch sử hủy: " + custErr;
            std::string bookingRollbackError;
            if (!booking_repository_.saveAll(originalBookings,
                                             bookingRollbackError)) {
                error += "; không thể khôi phục booking: " +
                         bookingRollbackError;
            }
            return false;
        }
        error.clear();
        return true;
    }
    error = "Không tìm thấy đơn đặt sân cần hủy.";
    return false;
}

bool BookingService::completeBooking(const std::string& requesterOwnerId,
                                     const std::string& bookingId,
                                     std::string& error) {
    LinkedList<VenueBookingRecord> bookings;
    if (!booking_repository_.loadAll(bookings, error)) return false;
    const LinkedList<VenueBookingRecord> originalBookings = bookings;
    VenueBookingRecord* booking = bookings.findIf(
        [&bookingId](const VenueBookingRecord& record) {
            return record.bookingId == bookingId;
        });
    if (booking != nullptr) {
        Booking domainBooking = BookingRepository::toDomain(*booking);
        if (!domainBooking.canBeCompletedBy(requesterOwnerId, error)) return false;

        std::string bookingDate = booking->date;
        if (bookingDate.size() == 10 && bookingDate[2] == '/' &&
            bookingDate[5] == '/') {
            bookingDate = bookingDate.substr(6, 4) + "-" +
                          bookingDate.substr(3, 2) + "-" +
                          bookingDate.substr(0, 2);
        }
        const int dateOrder = DateTime::compareDate(
            bookingDate, DateTime::today()
        );
        if (dateOrder > 0 ||
            (dateOrder == 0 &&
             DateTime::compareTime(DateTime::nowTime(), booking->endTime) < 0)) {
            error = "Chỉ có thể xác nhận hoàn tất sau khi ca đã kết thúc.";
            return false;
        }

        if (!domainBooking.complete(requesterOwnerId, error)) return false;
        *booking = BookingRepository::toRecord(domainBooking);
        if (!booking_repository_.saveAll(bookings, error)) return false;

        std::string custErr;
        if (!customer_service_.recordSuccessfulBooking(
                booking->customerId, booking->bookingId, custErr)) {
            error = "Không thể cập nhật lịch sử đặt thành công: " + custErr;
            std::string rollbackError;
            if (!booking_repository_.saveAll(originalBookings, rollbackError)) {
                error += "; không thể khôi phục booking: " + rollbackError;
            }
            return false;
        }
        error.clear();
        return true;
    }
    error = "Không tìm thấy đơn đặt sân cần hoàn tất.";
    return false;
}



