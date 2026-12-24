#include "Account/Customer.h"

using namespace std;

Customer::Customer(const string& user_id, const string& user_name, const string& password, const string& name, const string& phone_number)
    : User(user_id, user_name, password, name, phone_number), booking_count(0), cancel_count(0) {}

bool Customer::canManageVenue() const { return false; }
bool Customer::canUseRenterServices() const { return true; }

string Customer::get_account_type() const { 
    return "Customer"; 
}

bool Customer::reg_customer() const { 
    return booking_count >= 10; 
}

const std::string& Customer::getUserId() const { return user_id; }
int Customer::getBookingCount() const { return booking_count; }
int Customer::getCancelCount() const { return cancel_count; }
void Customer::recordBooking() { ++booking_count; }
void Customer::recordCancellation() { ++cancel_count; }

void Customer::setStatistics(int bookingCount, int cancelCount) {
    booking_count = bookingCount;
    cancel_count = cancelCount;
}

int Customer::getReliabilityRate() const {
    int total = booking_count + cancel_count;
    if (total == 0) return 100;
    return (booking_count * 100) / total;
}
