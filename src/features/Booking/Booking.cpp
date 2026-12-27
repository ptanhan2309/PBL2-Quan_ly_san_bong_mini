#include "Booking/Booking.h"

Booking::Booking()
    : status_(BookingStatus::PENDING), total_vnd_(0) {}

Booking::Booking(const std::string& id, const std::string& customer, const std::string& field,
                 const std::string& date, BookingStatus status, const std::string& ownerId,
                 const std::string& customerName, const std::string& customerPhone)
    : booking_id_(id), customer_id_(customer), field_id_(field), owner_id_(ownerId),
      date_(date), customer_name_(customerName), customer_phone_(customerPhone), status_(status), total_vnd_(0) {}

const std::string& Booking::getBookingId() const { return booking_id_; }
const std::string& Booking::getCustomerId() const { return customer_id_; }
const std::string& Booking::getCustomerName() const { return customer_name_; }
const std::string& Booking::getCustomerPhone() const { return customer_phone_; }
const std::string& Booking::getFieldId() const { return field_id_; }
const std::string& Booking::getDate() const { return date_; }
const std::string& Booking::getOwnerId() const { return owner_id_; }
BookingStatus Booking::getStatus() const { return status_; }
long long Booking::getTotalVnd() const { return total_vnd_; }
const LinkedList<BookingDetail>& Booking::getDetails() const { return details_; }

void Booking::addDetail(const BookingDetail& detail) {
    details_.push_back(detail);
    total_vnd_ += detail.getAmountVnd();
}

bool Booking::canBeCancelledBy(const std::string& customerId, std::string& error) const {
    if (!customer_id_.empty() && customerId != customer_id_) {
        error = u8"Không có quyền hủy đơn đặt sân của khách hàng khác.";
        return false;
    }
    if (status_ == BookingStatus::COMPLETED || status_ == BookingStatus::CANCELLED || status_ == BookingStatus::NO_SHOW) {
        error = u8"Đơn đã hoàn tất hoặc đã hủy, không thể hủy thêm.";
        return false;
    }
    return true;
}

bool Booking::cancel(const std::string& customerId, std::string& error) {
    if (!canBeCancelledBy(customerId, error)) return false;
    status_ = BookingStatus::CANCELLED;
    return true;
}

bool Booking::canBeCompletedBy(const std::string& ownerId, std::string& error) const {
    if (!owner_id_.empty() && ownerId != owner_id_) {
        error = u8"Không có quyền xác nhận đơn của cơ sở khác.";
        return false;
    }
    if (status_ == BookingStatus::CANCELLED || status_ == BookingStatus::NO_SHOW) {
        error = u8"Không thể hoàn tất đơn đã hủy.";
        return false;
    }
    if (status_ == BookingStatus::COMPLETED) {
        error = u8"Đơn này đã được xác nhận hoàn tất.";
        return false;
    }
    return true;
}

bool Booking::complete(const std::string& ownerId, std::string& error) {
    if (!canBeCompletedBy(ownerId, error)) return false;
    status_ = BookingStatus::COMPLETED;
    return true;
}

bool Booking::isActive() const {
    return status_ == BookingStatus::CONFIRMED || status_ == BookingStatus::PENDING;
}

bool Booking::isCompleted() const {
    return status_ == BookingStatus::COMPLETED;
}

bool Booking::isCancelled() const {
    return status_ == BookingStatus::CANCELLED;
}

long long Booking::calculateTotalVnd() const {
    long long sum = 0;
    for (auto* n = details_.get_head(); n != nullptr; n = n->next) {
        sum += n->data.getAmountVnd();
    }
    return sum;
}

std::string Booking::statusToText(BookingStatus status) {
    if (status == BookingStatus::CONFIRMED) return "CONFIRMED";
    if (status == BookingStatus::COMPLETED) return "COMPLETED";
    if (status == BookingStatus::CANCELLED) return "CANCELLED";
    if (status == BookingStatus::NO_SHOW) return "NO_SHOW";
    return "PENDING";
}

BookingStatus Booking::textToStatus(const std::string& status) {
    if (status == "CONFIRMED" || status == u8"Đã xác nhận") return BookingStatus::CONFIRMED;
    if (status == "COMPLETED" || status == "PAID" || status == u8"Đã hoàn tất" || status == u8"Đã hoàn thành" || status == u8"Đã thanh toán") return BookingStatus::COMPLETED;
    if (status == "CANCELLED" || status == u8"Đã hủy") return BookingStatus::CANCELLED;
    if (status == "NO_SHOW" || status == u8"Không đến") return BookingStatus::NO_SHOW;
    return BookingStatus::PENDING;
}
