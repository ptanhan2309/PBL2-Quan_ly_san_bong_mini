#include "GUI/Screens/Renter/TaoGiaiScreen.h"
#include "GUI/Widgets/Modal.h"

#include <algorithm>
#include <ctime>
#include <cstdio>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <imgui.h>

#include "GUI/App/Session.h"
#include "Core/DateTime.h"
#include "GUI/Theme/Theme.h"
#include "GUI/Widgets/Badge.h"
#include "GUI/Widgets/Button.h"
#include "GUI/Widgets/Card.h"
#include "GUI/Widgets/Layout.h"
#include "GUI/Widgets/ComboRadio.h"
#include "GUI/Widgets/DatePicker.h"
#include "GUI/Widgets/FormValidator.h"
#include "GUI/Widgets/InputFields.h"
#include "GUI/Widgets/Toast.h"
#include "GUI/Widgets/TimePicker.h"

namespace GUI::Screens::Renter {

namespace {

std::string ngayHienTai(int soNgayCongThem = 0) {
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);
    if (localTime == nullptr) {
        return {};
    }
    std::tm date = *localTime;
    date.tm_mday += soNgayCongThem;
    if (std::mktime(&date) == static_cast<std::time_t>(-1)) {
        return {};
    }
    std::ostringstream result;
    result << std::setfill('0') << std::setw(2) << date.tm_mday << '/'
           << std::setw(2) << (date.tm_mon + 1) << '/'
           << (date.tm_year + 1900);
    return result.str();
}

const char* tenTrangThaiGiai(GUI::App::TrangThaiGiaiDau tt) {
    switch (tt) {
        case GUI::App::TrangThaiGiaiDau::ChoDuyet:   return u8"Chờ duyệt";
        case GUI::App::TrangThaiGiaiDau::DaDuyet:    return u8"Đã duyệt";
        case GUI::App::TrangThaiGiaiDau::DangDienRa: return u8"Đang diễn ra";
        case GUI::App::TrangThaiGiaiDau::DaKetThuc:  return u8"Đã kết thúc";
        case GUI::App::TrangThaiGiaiDau::TuChoi:     return u8"Bị từ chối";
        case GUI::App::TrangThaiGiaiDau::HetHan: return u8"Hết hạn";
        case GUI::App::TrangThaiGiaiDau::DaHuy:      return u8"Đã hủy";
    }
    return u8"Không xác định";
}

}  // namespace

void TaoGiaiScreen::onEnter() {
    formTenGiai_.clear();
    formTenGiaiDaCham_ = false;
    daGuiYeuCau_ = false;
    formNgayBatDau_ = ngayHienTai();
    formNgayKetThuc_ = ngayHienTai(1);
    formSoDoi_ = 8;
    formSanIndex_ = -1;
    formGioBatDau_.clear();
    formGioKetThuc_.clear();
    formGhiChu_.clear();

    tableCols_ = {
        {u8"Mã giải", 90.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Tên giải đấu", 220.0f, ImGuiTableColumnFlags_None, 0.5f, true},
        {u8"Lịch diễn ra", 190.0f, ImGuiTableColumnFlags_WidthFixed, 0.5f, true},
        {u8"Sân thi đấu", 110.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Trạng thái", 130.0f, ImGuiTableColumnFlags_WidthFixed},
        {u8"Phản hồi / Lý do từ chủ sân", 250.0f, ImGuiTableColumnFlags_WidthStretch, 0.5f, true}
    };

    reloadViewModel();
}

void TaoGiaiScreen::onExit() {
}

void TaoGiaiScreen::reloadViewModel() {
    auto& facade = GUI::App::Facade::getInstance();
    facade.refreshCache();
    User* curUser = GUI::App::Session::getInstance().getUser();
    const std::string sanDaChon = (formSanIndex_ < 0 || static_cast<size_t>(formSanIndex_)>=danhSachSan_.size())
        ? std::string() : danhSachSan_[formSanIndex_].maSan;
    danhSachSan_ = facade.getDanhSachSanBong();
    danhSachSan_.erase(std::remove_if(danhSachSan_.begin(), danhSachSan_.end(),
        [](const GUI::App::SanBongInfo& san) { return san.dangBaoTri || !san.coSoHoatDong; }), danhSachSan_.end());

    formSanIndex_ = -1;
    tenSanChon_.clear();
    for (const auto& san : danhSachSan_) {
        if (san.maSan == sanDaChon) formSanIndex_ = static_cast<int>(tenSanChon_.size());
        tenSanChon_.push_back(san.tenCoSo + " - " + san.maSan + " - " + san.tenSan +
                              " (" + std::to_string(san.loaiSan) + u8" người)");
    }

    danhSachGiaiCuaToi_ = curUser ? facade.getGiaiDauCuaUser(curUser->get_phone_number())
                                 : std::vector<GUI::App::GiaiDauInfo>{};

    tableRows_.clear();
    for (const auto& g : danhSachGiaiCuaToi_) {
        Widgets::TableRow row;
        row.id = g.maGiai;
        row.oDuLieu = {
            g.maGiai,
            g.tenGiai,
            g.ngayBatDau + " -> " + g.ngayKetThuc + "\n" + g.khungGio,
            u8"Sân " + g.maSan,
            tenTrangThaiGiai(g.trangThai),
            g.ghiChuTuChoi.empty() ? "—" : g.ghiChuTuChoi
        };
        row.khoaSapXep = {"", "", DateTime::toIsoDate(g.ngayBatDau) + " " + g.khungGio};
        tableRows_.push_back(row);
    }
}

void TaoGiaiScreen::render() {
    renderFormTaoGiai();
    ImGui::Spacing();
    ImGui::Spacing();
    renderBangTheoDoiTrangThai();
}

void TaoGiaiScreen::renderFormTaoGiai() {
    Widgets::Card("card_renter_request_tournament", u8"Đăng ký tổ chức giải đấu bóng đá phong trào", [this]() {
        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
        ImGui::TextWrapped(u8"Chủ sân sẽ kiểm tra lịch và duyệt yêu cầu tổ chức giải.");
        ImGui::PopStyleColor();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        bool startDateValid = false, endDateValid = false;
        const float width = ImGui::GetContentRegionAvail().x;
        Widgets::HaiCot("renter_tour_form", 350, 350, width * 0.5f - 8, [&] {

        // 1. Tên giải đấu
        Widgets::InputTextValidated(
            u8"Tên giải đấu dự kiến (*)",
            "##r_t_name",
            formTenGiai_,
            u8"Ví dụ: Giải Vô Địch Khối Doanh Nghiệp Trẻ",
            formTenGiaiDaCham_,
            daGuiYeuCau_,
            Widgets::FormValidator::kiemTraTenGiaiDau,
            Widgets::FormValidator::chuanHoaTenGiaiDau
        );
        ImGui::Spacing();

        // 2. Ngày bắt đầu và kết thúc bằng DatePicker
        Widgets::DatePicker(u8"Ngày bắt đầu giải (*)", "##r_dp_start", formNgayBatDau_);
        ImGui::Spacing();

        Widgets::DatePicker(u8"Ngày kết thúc giải (*)", "##r_dp_end", formNgayKetThuc_);
        const std::string startIso = DateTime::toIsoDate(formNgayBatDau_);
        const std::string endIso = DateTime::toIsoDate(formNgayKetThuc_);
        startDateValid = !startIso.empty() &&
                                    !DateTime::isPastDate(startIso);
        endDateValid = !endIso.empty() && !startIso.empty() &&
                                  DateTime::compareDate(endIso, startIso) >= 0;
        Widgets::TimePicker(u8"Giờ bắt đầu mỗi ngày (*)", "##r_t_start_time", formGioBatDau_);
        Widgets::TimePicker(u8"Giờ kết thúc mỗi ngày (*)", "##r_t_end_time", formGioKetThuc_);
        if (!startDateValid) {
            ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::RedDanger);
            ImGui::TextWrapped(u8"Ngày bắt đầu không được ở trong quá khứ.");
            ImGui::PopStyleColor();
        }
        if (!endDateValid) {
            ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::RedDanger);
            ImGui::TextWrapped(u8"Ngày kết thúc phải cùng ngày hoặc sau ngày bắt đầu.");
            ImGui::PopStyleColor();
        }
        ImGui::Spacing();

        }, [&] {

        // 3. Số đội và Loại sân
        ImGui::TextUnformatted(u8"Số lượng đội bóng tham dự (*):");
        ImGui::SetNextItemWidth(Widgets::RongVua(180.0f));
        ImGui::InputInt("##r_t_teams", &formSoDoi_, 2, 4);
        if (formSoDoi_ < 4) formSoDoi_ = 4;
        if (formSoDoi_ > 32) formSoDoi_ = 32;
        ImGui::Spacing();

        Widgets::Combo(u8"Sân thi đấu (*)", "##r_combo_field", formSanIndex_, tenSanChon_,
                       tenSanChon_.empty() ? u8"Hiện không có sân đang nhận đặt chỗ." : nullptr);
        ImGui::Spacing();

        // 4. Ghi chú và điều lệ
        ImGui::TextUnformatted(u8"Ghi chú / Điều lệ dự kiến:");
        char descBuf[1024];
        std::snprintf(descBuf, sizeof(descBuf), "%s", formGhiChu_.c_str());
        ImGui::PushStyleColor(ImGuiCol_FrameBg, GUI::Theme::Colors::WhiteCard);
        ImGui::PushStyleColor(ImGuiCol_Border, GUI::Theme::Colors::InputBorder);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.5f);
        if (ImGui::InputTextMultiline("##r_t_notes", descBuf, sizeof(descBuf), ImVec2(-1.0f, 110.0f))) {
            formGhiChu_ = descBuf;
        }
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);

        });

        ImGui::Spacing();
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::BeginDisabled(!startDateValid || !endDateValid || formSanIndex_ < 0);
        const bool guiYeuCau = Widgets::NutChinh(u8"Gửi yêu cầu", ImVec2(200.0f, 42.0f));
        ImGui::EndDisabled();
        if (!guiYeuCau) return;

        daGuiYeuCau_ = true;
        const auto loiTen = Widgets::FormValidator::kiemTraTenGiaiDau(formTenGiai_);
        if (!loiTen.empty()) {
            Widgets::ToastLoi(loiTen);
            return;
        }
        const User* curUser = GUI::App::Session::getInstance().getUser();
        if (!curUser) {
            Widgets::ToastLoi(u8"Vui lòng đăng nhập để gửi yêu cầu.");
            return;
        }

        GUI::App::GiaiDauInfo gMoi;
        gMoi.tenGiai = formTenGiai_;
        gMoi.sdtKhach = curUser->get_phone_number();
        gMoi.ngayBatDau = formNgayBatDau_;
        gMoi.ngayKetThuc = formNgayKetThuc_;
        gMoi.maSan = danhSachSan_[formSanIndex_].maSan;
        gMoi.khungGio = formGioBatDau_ + " - " + formGioKetThuc_;
        gMoi.moTa = u8"Số đội: " + std::to_string(formSoDoi_) + u8" đội. " + formGhiChu_;

        const auto kq = GUI::App::Facade::getInstance().guiYeuCauTaoGiai(gMoi);
        if (!kq.ok) {
            Widgets::ToastLoi(kq.loi);
            return;
        }

        Widgets::ToastThanhCong(u8"Đã gửi yêu cầu tổ chức giải.");
        formTenGiai_.clear();
        formTenGiaiDaCham_ = false;
        daGuiYeuCau_ = false;
        formGhiChu_.clear();
        reloadViewModel();
    });
}

void TaoGiaiScreen::renderBangTheoDoiTrangThai() {
    Widgets::Card("card_renter_tour_status", u8"Danh sách giải đấu bạn đã đăng ký & Trạng thái phê duyệt", [this]() {
        if (tableRows_.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::MutedText);
            ImGui::TextUnformatted(u8"Bạn chưa gửi yêu cầu tổ chức giải đấu nào.");
            ImGui::PopStyleColor();
            return;
        }

        Widgets::Table(
            "tbl_renter_tournaments",
            tableCols_,
            tableRows_,
            tableState_,
            [](const Widgets::TableRow& row, int col) {
                if (col == 4) {
                    // Cột trạng thái
                    const std::string& tt = row.oDuLieu[4];
                    if (tt == u8"Chờ duyệt") {
                        Widgets::BadgeBaoTri(tt.c_str());
                    } else if (tt == u8"Đã duyệt") {
                        Widgets::BadgeTrong(tt.c_str());
                    } else if (tt == u8"Đang diễn ra") {
                        Widgets::BadgeNoiBat(tt.c_str());
                    } else if (tt == u8"Bị từ chối" || tt == u8"Đã hủy") {
                        Widgets::BadgeCanhBao(tt.c_str());
                    } else {
                        Widgets::Badge(tt.c_str(), GUI::Theme::Colors::GrayHover, GUI::Theme::Colors::DarkText);
                    }
                } else if (col == 5) {
                    // Lý do phản hồi từ chủ sân
                    if (row.oDuLieu[4] == u8"Bị từ chối") {
                        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::RedDanger);
                        Widgets::TextCell(row.oDuLieu[5].c_str(), 0.5f, true);
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Text, GUI::Theme::Colors::DarkText);
                        Widgets::TextCell(row.oDuLieu[5].c_str(), 0.5f, true);
                        ImGui::PopStyleColor();
                    }
                } else if (col == 1 || col == 2) {
                    Widgets::TextCell(row.oDuLieu[col].c_str(), 0.5f, true);
                } else {
                    Widgets::TextCell(row.oDuLieu[col].c_str());
                }
            }, [this](const Widgets::TableRow& row){tableState_.idDangChon=row.id;}
        );
        const auto selected=tableState_.idDangChon;
        auto it=std::find_if(tableRows_.begin(),tableRows_.end(),[&](const auto& row){return row.id==selected;});
        if(it!=tableRows_.end() && it->oDuLieu[4]==u8"Chờ duyệt" && Widgets::NutNguyHiem(u8"Rút yêu cầu đã chọn"))
            Widgets::MoModalXacNhan(u8"Xác nhận rút yêu cầu");
        Widgets::ModalXacNhan(u8"Xác nhận rút yêu cầu",u8"Bạn muốn rút yêu cầu tổ chức giải này?",[this,selected](){
            auto result=GUI::App::Facade::getInstance().rutYeuCauGiai(selected);
            if(result.ok)reloadViewModel();else Widgets::ToastLoi(result.loi);
        });

    });
}

}  // namespace GUI::Screens::Renter
