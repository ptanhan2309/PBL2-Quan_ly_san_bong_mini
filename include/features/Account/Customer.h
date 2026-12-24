#ifndef NGUOITHUE_H
#define NGUOITHUE_H
#include <string>
#include "Account/User.h"

// LÝ DO CHỌN: Customer kế thừa User, đóng gói toàn bộ thống kê và nghiệp vụ của khách hàng thuê sân.
class Customer : public User {
private:
    int booking_count;
    int cancel_count;
public:
    Customer(
        const std::string& user_id = "",
        const std::string& user_name = "",
        const std::string& password = "",
        const std::string& name = "",
        const std::string& phone_number = ""
    );
    
    bool canManageVenue() const override;
    bool canUseRenterServices() const override;
    std::string get_account_type() const override;

    bool reg_customer() const;

    const std::string& getUserId() const;
    int getBookingCount() const;
    int getCancelCount() const;
    void recordBooking();
    void recordCancellation();
    void setStatistics(int bookingCount, int cancelCount);

    int getReliabilityRate() const;
};
#endif
