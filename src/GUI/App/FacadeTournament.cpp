#include "GUI/App/Facade.h"

#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "Core/DateTime.h"
#include "Field/Field.h"
#include "GUI/App/Session.h"
#include "GUI/App/FacadeMappers.h"

namespace GUI::App {

using namespace detail;

std::vector<GiaiDauInfo> Facade::getDanhSachGiaiDau() const {
    User* owner = Session::getInstance().getUser();
    std::vector<GiaiDauInfo> list;
    if (!owner || !owner->canManageVenue()) return list;
    for (const auto& g : danhSachGiaiDau_) {
        for (const auto& f : danhSachSan_) {
            if (f.maSan == g.maSan && f.ownerUserId == owner->get_user_id()) { list.push_back(g); break; }
        }
    }
    return list;
}

std::vector<GiaiDauInfo> Facade::getYeuCauGiaiDauChoDuyet() const {
    std::vector<GiaiDauInfo> ds;
    const std::vector<GiaiDauInfo> cuaChuSan = getDanhSachGiaiDau();
    // Lấy ra từ bản sao hàng đợi để giữ thứ tự gửi mà không làm mất hàng đợi gốc.
    for (Queue<std::string> q = hangDoiChoDuyet_; !q.isEmpty(); q.dequeue()) {
        for (const auto& g : cuaChuSan) {
            if (g.maGiai == q.front()) { ds.push_back(g); break; }
        }
    }
    return ds;
}

int Facade::getSoLuongYeuCauChoDuyet() const { return static_cast<int>(getYeuCauGiaiDauChoDuyet().size()); }

GiaiDauInfo* Facade::getGiaiDau(const std::string& maGiai) {
    User* owner = Session::getInstance().getUser();
    if (!owner || !owner->canManageVenue()) return nullptr;
    for (auto& g : danhSachGiaiDau_) {
        if (g.maGiai != maGiai) continue;
        for (const auto& f : danhSachSan_) {
            if (f.maSan == g.maSan && f.ownerUserId == owner->get_user_id()) return &g;
        }
    }
    return nullptr;
}

KetQua Facade::duyetGiaiDau(const std::string& maGiai,long long price) {
    if (!getGiaiDau(maGiai)) return {false, u8"Bạn không có quyền quản lý giải đấu hoặc sân bóng này."};
    std::string error;
    if (!tournament_service_.duyetGiaiDau(maGiai, error,price)) return {false, error};
    refreshCache();
    return {true, ""};
}

KetQua Facade::tuChoiGiaiDau(const std::string& maGiai, const std::string& lyDo) {
    if (!getGiaiDau(maGiai)) return {false, u8"Bạn không có quyền quản lý giải đấu hoặc sân bóng này."};
    std::string error;
    if (!tournament_service_.tuChoiGiaiDau(maGiai, lyDo, error)) return {false, error};
    refreshCache();
    return {true, ""};
}

KetQua Facade::taoGiaiDauThuCong(const GiaiDauInfo& giaiMoi) {
    if (!getSanBong(giaiMoi.maSan)) return {false, u8"Bạn không có quyền quản lý giải đấu hoặc sân bóng này."};
    Tournament t = toTournament(giaiMoi, TournamentStatus::CONFIRMED);
    std::string outId, error;
    if (!tournament_service_.taoGiaiDauThuCong(t, outId, error)) return {false, error};
    refreshCache();
    return {true, ""};
}

KetQua Facade::suaGiaiDau(const GiaiDauInfo& giaiCapNhat) {
    const auto* existing = getGiaiDau(giaiCapNhat.maGiai);
    if (!existing || !getSanBong(giaiCapNhat.maSan)) {
        return {false, u8"Chỉ chủ sân có quyền sửa giải và chuyển sang sân thuộc cơ sở của mình."};
    }
    if (existing->trangThai == TrangThaiGiaiDau::TuChoi ||
        existing->trangThai == TrangThaiGiaiDau::DaHuy ||
        existing->trangThai == TrangThaiGiaiDau::DaKetThuc) {
        return {false, u8"Giải đã đóng, không thể sửa."};
    }
    Tournament t = toTournament(giaiCapNhat, static_cast<TournamentStatus>(existing->trangThai));
    auto* oldField=getSanBong(existing->maSan); auto* newField=getSanBong(giaiCapNhat.maSan);
    if(!oldField||!newField||oldField->facilityId!=newField->facilityId) return {false,"Không chuyển giải sang cơ sở khác."};
    t.setRequesterUserId(existing->requesterId); t.setPriceVnd(existing->giaThue);
    t.setRequesterName(existing->tenKhachDat);
    std::string error;
    if (!tournament_service_.suaGiaiDau(t, error)) return {false, error};
    refreshCache();
    return {true, ""};
}

KetQua Facade::huyGiaiDau(const std::string& maGiai) {
    if (!getGiaiDau(maGiai)) return {false, u8"Bạn không có quyền quản lý giải đấu hoặc sân bóng này."};
    std::string error;
    if (!tournament_service_.huyGiaiDau(maGiai, error)) return {false, error};
    refreshCache();
    return {true, ""};
}

}  // namespace GUI::App
