#ifndef USER_H
#define USER_H
#include<string>

class User{
protected: 
    std::string user_id;
    std::string user_name;
    std::string password;
    std::string name;
    std::string phone_number;
public: 
    User(
        const std::string& user_id,
        const std::string& user_name,
        const std::string& password,
        const std::string& name,
        const std::string& phone_number
    );
    virtual ~User();

    std::string get_user_id() const;
    std::string get_user_name() const;
    std::string get_name() const;
    std::string get_phone_number() const;
    std::string get_password() const;
    bool verifyPassword(const std::string& candidate) const;

    void rename(const std::string& new_name);
    void update_phone_number(const std::string& new_phone_number);
    void update_pw(const std::string& new_password);

    // LÝ DO CHỌN: Mỗi loại tài khoản xác định quyền qua hàm ảo; Facade kiểm tra thêm chủ sở hữu của từng bản ghi.
    virtual bool canManageVenue() const = 0;
    virtual bool canUseRenterServices() const = 0;
    virtual std::string get_account_type() const = 0;
};
#endif
