#include <cassert>
#include <iostream>

#include "Account/Customer.h"
#include "Customer/Review.h"
#include "Repository/CustomerRepository.h"
#include "Repository/VenueRepository.h"
#include "Service/CustomerService.h"
#include "Storage/FileManager.h"

int main() {
    FileManager fileManager;
    CustomerRepository customerRepository(fileManager);
    CustomerService customerService(customerRepository);

    Customer customer;
    std::string error;
    assert(customerRepository.findCustomerByUserId("US02", customer, error));
    assert(customer.getUserId() == "US02");
    assert(customer.get_phone_number() == "0909876543");

    const int originalBookings = customer.getBookingCount();
    const int originalCancellations = customer.getCancelCount();

    assert(customerService.recordCancellation("US02", error));
    assert(customerRepository.findCustomerByUserId("US02", customer, error));
    assert(customer.getCancelCount() == originalCancellations + 1);

    assert(customerService.recordSuccessfulBooking("US02", error));
    assert(customerRepository.findCustomerByUserId("US02", customer, error));
    assert(customer.getBookingCount() == originalBookings + 1);

    customer.setStatistics(originalBookings, originalCancellations);
    assert(customerRepository.updateCustomer(customer, error));

    Review invalidRating("RV99", "US02", "S5-01", "BK-0001", 6,
                         "2026-11-06", "Good field");
    assert(!customerService.addReview(invalidRating, error));
    assert(!error.empty());

    Review emptyComment("RV99", "US02", "S5-01", "BK-0001", 5,
                        "2026-11-06", "");
    assert(!customerService.addReview(emptyComment, error));
    assert(!error.empty());

    VenueRepository venue(fileManager);
    LinkedList<VenueBookingRecord> bookings;
    assert(venue.loadBookings(bookings, error));
    const auto originalBookingRecords = bookings;
    bookings.push_back({"BK-TEST-REVIEW", "S5-04", "US09", "US02", "Khách kiểm thử",
                        "0909876543", "2020-01-01", "08:00", "09:00", 60, 100000, "COMPLETED"});
    assert(venue.saveBookings(bookings, error));
    LinkedList<std::string> originalReviews;
    assert(fileManager.readAllLines("data/reviews.txt", originalReviews, error));
    Review wrongBooking("", "US02", "S5-04", "BK-000006", 5, "", "Không thuộc đơn này");
    assert(!customerService.addReview(wrongBooking, error));
    Review earnedReview("", "US02", "S5-04", "", 5, "", "Sân sạch");
    assert(customerService.addReview(earnedReview, error));
    LinkedList<Review> reviews;
    assert(customerRepository.loadAllReviews(reviews, error));
    const auto* saved = reviews.findIf([](const Review& review) {
        return review.getFieldId() == "S5-04" && review.getCustomerId() == "US02";
    });
    assert(saved && saved->getBookingId() == "BK-TEST-REVIEW");
    Review edit(saved->getReviewId(), "US02", "S5-04", "", 4, "", "Cập nhật đánh giá");
    assert(customerService.addOrUpdateReview(edit, error));
    assert(!customerService.addReview(earnedReview, error));
    assert(fileManager.writeAllLines("data/reviews.txt", originalReviews, error));
    assert(venue.saveBookings(originalBookingRecords, error));

    std::cout << "CUSTOMER PROFILE, STATISTICS AND REVIEW TESTS PASSED!\n";
    return 0;
}
