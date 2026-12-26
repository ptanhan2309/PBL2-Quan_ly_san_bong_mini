#include "Repository/CustomerRepository.h"
#include "Repository/VenueRepository.h"
#include "Booking/Booking.h"
#include "Core/DateTime.h"

#include <charconv>
#include <sstream>

#include "Account/Customer.h"
#include "Core/HashTable.h"
#include "Core/LinkedList.h"
#include "Customer/Review.h"
#include "Storage/FileManager.h"

namespace {

const std::string* layTruong(const LinkedList<std::string>& tokens, size_t index);

void tachTruong(const std::string& line, LinkedList<std::string>& tokens) {
    tokens.clear();
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        tokens.push_back(token);
    }
}

int docSoLuot(const std::string* value, int macDinh) {
    if (!value || value->empty()) return macDinh;

    int result = 0;
    const char* end = value->data() + value->size();
    const auto parsed = std::from_chars(value->data(), end, result);
    return parsed.ec == std::errc{} && parsed.ptr == end && result >= 0
        ? result : macDinh;
}

bool parseCustomer(const LinkedList<std::string>& parts, size_t offset,
                   Customer& customer) {
    const std::string* id = layTruong(parts, offset);
    const std::string* userName = layTruong(parts, offset + 1);
    const std::string* password = layTruong(parts, offset + 2);
    const std::string* name = layTruong(parts, offset + 3);
    const std::string* phone = layTruong(parts, offset + 4);
    if (!id || !userName || !password || !name || !phone) return false;

    customer = Customer(*id, *userName, *password, *name, *phone);
    customer.setStatistics(docSoLuot(layTruong(parts, offset + 5), 0),
                           docSoLuot(layTruong(parts, offset + 6), 0));
    return true;
}

void hopNhatHoSoKhach(const LinkedList<std::string>& customerLines,
                      const LinkedList<std::string>& accountLines,
                      LinkedList<Customer>& customers) {
    HashTable<std::string, Customer> accounts;
    LinkedList<std::string> accountIds;
    LinkedList<std::string> parts;
    for (const auto* node = accountLines.get_head(); node; node = node->next) {
        tachTruong(node->data, parts);
        const auto* kind = layTruong(parts, 0);
        Customer account;
        if (kind && *kind == "CUSTOMER" && parseCustomer(parts, 1, account) &&
            !accounts.contains(account.getUserId())) {
            accounts.insert(account.getUserId(), account);
            accountIds.push_back(account.getUserId());
        }
    }

    for (const auto* node = customerLines.get_head(); node; node = node->next) {
        tachTruong(node->data, parts);
        Customer customer;
        if (!parseCustomer(parts, 0, customer)) continue;

        // LÝ DO CHỌN: Tài khoản giữ thông tin mới nhất, hồ sơ khách giữ thống kê.
        const auto* account = accounts.find(customer.getUserId());
        if (account) {
            customer = *account;
            customer.setStatistics(
                docSoLuot(layTruong(parts, 5), account->getBookingCount()),
                docSoLuot(layTruong(parts, 6), account->getCancelCount()));
            accounts.remove(customer.getUserId());
        }
        customers.push_back(customer);
    }

    for (const auto* node = accountIds.get_head(); node; node = node->next) {
        const auto* account = accounts.find(node->data);
        if (account) customers.push_back(*account);
    }
}

HashTable<std::string, Customer> taoChiMucKhach(const LinkedList<Customer>& customers) {
    HashTable<std::string, Customer> index;
    for (const auto* node = customers.get_head(); node; node = node->next) {
        index.insert(node->data.getUserId(), node->data);
        index.insert(node->data.get_phone_number(), node->data);
    }
    return index;
}

const std::string* layTruong(const LinkedList<std::string>& tokens, size_t index) {
    size_t i = 0;
    for (auto* node = tokens.get_head(); node != nullptr; node = node->next) {
        if (i == index) return &node->data;
        ++i;
    }
    return nullptr;
}

}  // namespace

CustomerRepository::CustomerRepository(FileManager& fileManager)
    : file_manager_(fileManager),
      customer_index_loaded_(false) {}

void CustomerRepository::indexCustomer(const Customer& customer) {
    customer_index_.insert(customer.getUserId(), customer);
    customer_index_.insert(customer.get_phone_number(), customer);
}

void CustomerRepository::loadCustomerIndex() const {
    if (customer_index_loaded_) return;

    LinkedList<std::string> customerLines;
    LinkedList<std::string> accountLines;
    std::string customerError;
    std::string accountError;
    const bool customersLoaded = file_manager_.readAllLines(
        "data/customers.txt", customerLines, customerError);
    const bool accountsLoaded = file_manager_.readAllLines(
        "data/accounts.txt", accountLines, accountError);

    LinkedList<Customer> customers;
    if (!customersLoaded) customerLines.clear();
    if (!accountsLoaded) accountLines.clear();
    hopNhatHoSoKhach(customerLines, accountLines, customers);
    customer_index_ = taoChiMucKhach(customers);
    customer_file_error_ = std::move(customerError);
    account_file_error_ = std::move(accountError);
    customer_index_loaded_ = customersLoaded && accountsLoaded;
}

bool CustomerRepository::findCustomerByUserId(const std::string& userId,
                                              Customer& out,
                                              std::string& error) const {
    error.clear();
    loadCustomerIndex();
    const Customer* found = customer_index_.find(userId);
    if (found != nullptr) {
        out = *found;
        return true;
    }

    if (!account_file_error_.empty()) {
        error = account_file_error_;
        return false;
    }
    if (!customer_file_error_.empty()) {
        error = customer_file_error_;
        return false;
    }
    error = "Khong tim thay ho so khach hang: " + userId;
    return false;
}

bool CustomerRepository::loadAllCustomers(LinkedList<Customer>& out, std::string& error) const {
    out.clear();
    customer_index_loaded_ = false;
    LinkedList<std::string> customerLines;
    if (!file_manager_.readAllLines("data/customers.txt", customerLines, error)) {
        return false;
    }

    LinkedList<std::string> accountLines;
    const bool accountsLoaded =
        file_manager_.readAllLines("data/accounts.txt", accountLines, error);
    if (!accountsLoaded) accountLines.clear();
    hopNhatHoSoKhach(customerLines, accountLines, out);
    if (accountsLoaded) {
        customer_index_ = taoChiMucKhach(out);
        customer_file_error_.clear();
        account_file_error_.clear();
        customer_index_loaded_ = true;
    } else {
        account_file_error_ = error;
    }
    return true;
}

bool CustomerRepository::saveCustomer(const Customer& customer, std::string& error) {
    LinkedList<std::string> lines;
    if (!file_manager_.readAllLines("data/customers.txt", lines, error)) {
        return false;
    }
    std::string serialized =
        FileManager::join(customer.getUserId()) + "|" +
        FileManager::join(customer.get_user_name()) + "|" +
        FileManager::join(customer.get_password()) + "|" +
        FileManager::join(customer.get_name()) + "|" +
        FileManager::join(customer.get_phone_number()) + "|" +
        std::to_string(customer.getBookingCount()) + "|" +
        std::to_string(customer.getCancelCount());
    lines.push_back(serialized);
    if (!file_manager_.writeAllLines("data/customers.txt", lines, error)) {
        return false;
    }
    if (customer_index_loaded_) {
        customer_index_loaded_ = false;
        indexCustomer(customer);
        customer_index_loaded_ = true;
    }
    return true;
}

bool CustomerRepository::updateCustomer(const Customer& customer, std::string& error) {
    LinkedList<std::string> lines;
    if (!file_manager_.readAllLines("data/customers.txt", lines, error)) {
        return false;
    }
    std::string serialized =
        FileManager::join(customer.getUserId()) + "|" +
        FileManager::join(customer.get_user_name()) + "|" +
        FileManager::join(customer.get_password()) + "|" +
        FileManager::join(customer.get_name()) + "|" +
        FileManager::join(customer.get_phone_number()) + "|" +
        std::to_string(customer.getBookingCount()) + "|" +
        std::to_string(customer.getCancelCount());

    const bool found = lines.replaceFirstIf(
        [&customer](const std::string& line) {
            LinkedList<std::string> parts;
            tachTruong(line, parts);
            const std::string* id = layTruong(parts, 0);
            return id && *id == customer.getUserId();
        },
        serialized);
    if (!found) {
        lines.push_back(serialized);
    }
    if (!file_manager_.writeAllLines("data/customers.txt", lines, error)) {
        return false;
    }

    // Äá»“ng bá»™ sá»‘ liá»‡u sang accounts.txt
    LinkedList<std::string> accLines;
    if (file_manager_.readAllLines("data/accounts.txt", accLines, error)) {
        std::string accountSerialized =
            "CUSTOMER|" +
            FileManager::join(customer.getUserId()) + "|" +
            FileManager::join(customer.get_user_name()) + "|" +
            FileManager::join(customer.get_password()) + "|" +
            FileManager::join(customer.get_name()) + "|" +
            FileManager::join(customer.get_phone_number()) + "|" +
            std::to_string(customer.getBookingCount()) + "|" +
            std::to_string(customer.getCancelCount());
        accLines.replaceFirstIf(
            [&customer](const std::string& line) {
                LinkedList<std::string> parts;
                tachTruong(line, parts);
                const std::string* kind = layTruong(parts, 0);
                const std::string* id = layTruong(parts, 1);
                return kind && *kind == "CUSTOMER" && id &&
                       *id == customer.getUserId();
            },
            std::move(accountSerialized));
        if (!file_manager_.writeAllLines("data/accounts.txt", accLines, error)) {
            customer_index_loaded_ = false;
            return false;
        }
    } else {
        customer_index_loaded_ = false;
        return true;
    }
    if (customer_index_loaded_) {
        customer_index_loaded_ = false;
        customer_index_.removeIf(
            [&customer](const Entry<std::string, Customer>& entry) {
                return entry.value.getUserId() == customer.getUserId();
            });
        indexCustomer(customer);
        customer_index_loaded_ = true;
    }
    return true;
}

bool CustomerRepository::saveReview(const Review& review, std::string& error) {
    LinkedList<std::string> lines;
    if (!file_manager_.readAllLines("data/reviews.txt", lines, error)) {
        return false;
    }

    std::string custName = review.getCustomerName();
    if (custName.empty()) {
        custName = review.getCustomerId();
        Customer c("", "", "", "", "");
        std::string ignoredErr;
        if (findCustomerByUserId(review.getCustomerId(), c, ignoredErr)) {
            custName = c.get_name();
        }
    }

    std::string serialized =
        FileManager::join(review.getReviewId()) + "|" +
        FileManager::join(custName) + "|" +
        FileManager::join(review.getCustomerId()) + "|" +
        FileManager::join(review.getFieldId()) + "|" +
        std::to_string(review.getRating()) + "|" +
        FileManager::join(review.getCreatedAt()) + "|" +
        FileManager::join(review.getComment()) + "|" +
        FileManager::join(review.getBookingId());

    const bool found = lines.replaceFirstIf(
        [&review](const std::string& line) {
            LinkedList<std::string> parts;
            tachTruong(line, parts);
            const std::string* id = layTruong(parts, 0);
            return id && *id == review.getReviewId();
        },
        serialized);
    if (!found) {
        lines.push_back(serialized);
    }
    return file_manager_.writeAllLines("data/reviews.txt", lines, error);
}

bool CustomerRepository::loadAllReviews(LinkedList<Review>& out, std::string& error) const {
    out.clear();
    // LÃ DO CHá»ŒN: LinkedList náº¡p danh sÃ¡ch nháº­n xÃ©t Ä‘Ã¡nh giÃ¡ tá»« reviews.txt tuáº§n tá»±.
    LinkedList<std::string> lines;
    if (!file_manager_.readAllLines("data/reviews.txt", lines, error)) {
        return false;
    }
    for (auto* node = lines.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        if (parts.size() < 7) continue;
        const std::string* id = layTruong(parts, 0);
        const std::string* custName = layTruong(parts, 1);
        const std::string* custPhone = layTruong(parts, 2);
        const std::string* fieldId = layTruong(parts, 3);
        const std::string* starStr = layTruong(parts, 4);
        const std::string* date = layTruong(parts, 5);
        const std::string* content = layTruong(parts, 6);
        const std::string* bookingId = layTruong(parts, 7);

        int stars = 5;
        if (starStr) {
            try { stars = std::stoi(*starStr); } catch (...) {}
        }
        Review r(id ? *id : "",
                 custPhone ? *custPhone : "",
                 fieldId ? *fieldId : "",
                 bookingId ? *bookingId : "",
                 stars,
                 date ? *date : "",
                 content ? *content : "",
                 custName ? *custName : "");
        out.push_back(r);
    }
    return true;
}

bool CustomerRepository::hasCompletedBooking(const std::string& customerId,
                                             const std::string& fieldId) const {
    Customer customer;
    std::string error, bookingId;
    return findCustomerByUserId(customerId, customer, error) &&
           resolveCompletedBooking(customer, fieldId, "", bookingId, error);
}

bool CustomerRepository::resolveCompletedBooking(const Customer& customer,
                                                 const std::string& fieldId,
                                                 const std::string& requestedId,
                                                 std::string& bookingId,
                                                 std::string& error) const {
    bookingId.clear();
    VenueRepository venue(file_manager_);
    LinkedList<VenueBookingRecord> bookings;
    if (!venue.loadBookings(bookings, error)) return false;

    // LÝ DO CHỌN: Giao diện chọn sân, nên khi chưa có mã đơn thì gắn với ca hoàn tất gần nhất.
    const VenueBookingRecord* latest = nullptr;
    std::string latestDate;
    for (auto* n = bookings.get_head(); n; n = n->next) {
        const auto& b = n->data;
        if (b.bookingId.empty() || b.fieldId != fieldId ||
            (!requestedId.empty() && b.bookingId != requestedId) ||
            Booking::textToStatus(b.status) != BookingStatus::COMPLETED ||
            (b.customerId != customer.getUserId() &&
             !(b.customerId.empty() && b.customerPhone == customer.get_phone_number()))) continue;

        const std::string date = DateTime::toIsoDate(b.date);
        if (date.empty() || !DateTime::isValidTime(b.endTime)) continue;
        if (!latest || date > latestDate || (date == latestDate && b.endTime > latest->endTime)) {
            latest = &b;
            latestDate = date;
        }
    }
    if (!latest) {
        error = u8"Đánh giá phải gắn với ca đã hoàn tất của bạn tại sân này.";
        return false;
    }
    bookingId = latest->bookingId;
    return true;
}

bool CustomerRepository::isBookingRecorded(const std::string& bookingId) const {
    if (bookingId.empty()) return false;
    LinkedList<std::string> lines;
    std::string err;
    if (!file_manager_.readAllLines("data/recorded_bookings.txt", lines, err)) {
        return false;
    }
    for (auto* node = lines.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        const std::string* id = layTruong(parts, 0);
        if (id && *id == bookingId) return true;
    }
    return false;
}

bool CustomerRepository::recordBookingId(const std::string& bookingId,
                                         const std::string& customerId,
                                         const std::string& type,
                                         std::string& error) {
    if (bookingId.empty()) return true;
    LinkedList<std::string> lines;
    if (!file_manager_.readAllLines("data/recorded_bookings.txt", lines, error)) {
        return false;
    }
    std::string line = FileManager::join(bookingId) + "|" +
                       FileManager::join(customerId) + "|" +
                       FileManager::join(type);
    lines.push_back(line);
    return file_manager_.writeAllLines("data/recorded_bookings.txt", lines, error);
}
