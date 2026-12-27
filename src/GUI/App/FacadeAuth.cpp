#include "GUI/App/Facade.h"

#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "Core/DateTime.h"
#include "Field/Field.h"
#include "GUI/App/Session.h"
#include "GUI/Screens/Owner/OwnerShellScreen.h"
#include "GUI/Screens/Renter/RenterShellScreen.h"
#include "GUI/App/FacadeMappers.h"

namespace GUI::App {

using namespace detail;

bool Facade::kiemTraSDTDaTonTai(const std::string& sdt) const {
    for (auto* node = danhSachUser_.get_head(); node; node = node->next) {
        if (node->data && node->data->get_phone_number() == sdt) return true;
    }
    return false;
}

KetQuaDuLieu<std::shared_ptr<User>> Facade::dangNhap(const std::string& sdt, const std::string& matKhau) {
    const auto loaded = loadData();
    if (!loaded.ok) return {false, loaded.loi, nullptr};
    std::string err;
    std::shared_ptr<User> user = account_service_.authenticate(sdt, matKhau, err);
    if (!user) {
        if (!kiemTraSDTDaTonTai(sdt)) return {false, u8"Số điện thoại này chưa được đăng ký trong hệ thống.", nullptr};
        return {false, u8"Mật khẩu đăng nhập không chính xác.", nullptr};
    }
    Session::getInstance().login(user, user->get_account_type());
    return {true, "", user};
}

KetQua Facade::dangKyNguoiThue(const std::string& hoTen, const std::string& sdt, const std::string& matKhau) {
    const auto loaded = loadData();
    if (!loaded.ok) return loaded;
    std::string err;
    if (!account_service_.registerCustomer(hoTen, sdt, matKhau, err)) {
        return {false, err};
    }
    refreshCache();
    return {true, ""};
}

KetQua Facade::dangKyChuSan(const std::string& hoTen, const std::string& sdt, const std::string& matKhau,
                            const std::string& tenCoSo, const std::string& diaChi) {
    const auto loaded = loadData();
    if (!loaded.ok) return loaded;
    std::string err;
    if (!account_service_.registerOwner(hoTen, sdt, matKhau, tenCoSo, diaChi, err)) {
        return {false, err};
    }
    refreshCache();
    return {true, ""};
}

void Facade::moManHinhChinhChoUser(User* user, ScreenManager& sm) {
    if (!user) return;
    if (user->canManageVenue()) {
        sm.replace(std::make_unique<GUI::Screens::Owner::OwnerShellScreen>());
    } else {
        sm.replace(std::make_unique<GUI::Screens::Renter::RenterShellScreen>());
    }
}

}  // namespace GUI::App
