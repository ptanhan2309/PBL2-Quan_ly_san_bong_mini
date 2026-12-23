#ifndef CUSTOMER_SERVICE_H
#define CUSTOMER_SERVICE_H

#include <string>
#include "Core/HashTable.h"
#include "Core/LinkedList.h"
#include "Customer/Review.h"

class Customer;
class CustomerRepository;

// LÝ DO CHỌN: CustomerService tập trung quản lý hồ sơ, thống kê booking và đánh giá.
class CustomerService {
private:
    CustomerRepository& customer_repository_;

public:
    explicit CustomerService(CustomerRepository& customerRepository);

    // Đánh giá
    bool addReview(const Review& review, std::string& error);
    bool addOrUpdateReview(const Review& review, std::string& error);
    bool getAllReviews(LinkedList<Review>& outReviews, std::string& error) const;
    bool getAverageRatingOverall(float& outScore, std::string& error) const;
    // LÝ DO CHỌN: Caller tra cứu theo fieldId, không cần thứ tự khóa; HashTable trung bình O(1).
    bool getAverageRatingsMap(HashTable<std::string, float>& outMap,
                              std::string& error) const;

    // Khách hàng & thống kê (chống ghi nhận trùng lặp bằng bookingId)
    bool recordSuccessfulBooking(const std::string& userId, std::string& error);
    bool recordSuccessfulBooking(const std::string& userId, const std::string& bookingId, std::string& error);
    bool recordCancellation(const std::string& userId, std::string& error);
    bool recordCancellation(const std::string& userId, const std::string& bookingId, std::string& error);

    bool getAllCustomers(LinkedList<Customer>& outList, std::string& error) const;
    bool findCustomer(const std::string& idOrPhone, Customer& out, std::string& error) const;
};

#endif
