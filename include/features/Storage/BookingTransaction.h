#pragma once
#include <string>
// LÝ DO CHỌN: nhật ký snapshot cố định cho ba file thay đổi khi kết thúc/hủy đơn.
class BookingTransaction {
    bool active_=false;
public:
    static bool recover(std::string& error);
    bool begin(std::string& error);
    bool commit(std::string& error);
    ~BookingTransaction();
};
