#pragma once

#include <functional>
#include <map>
#include <string>

#include "Core/LinkedList.h"
#include "GUI/App/Screen.h"
#include "Repository/VenueRepository.h"
#include "Service/SuggestionService.h"
#include "Service/VenueService.h"

namespace GUI::Screens::Renter {

// LÝ DO CHỌN: ViewModel dùng LinkedList theo cấu trúc nghiệp vụ, còn dữ liệu
// được nạp theo sự kiện để render không đọc file trong mỗi frame.
class DatSanScreen : public GUI::App::Screen {
public:
    explicit DatSanScreen(std::function<void()> onXemLichCuaToi = nullptr);
    ~DatSanScreen() override = default;

    void onEnter() override;
    void render() override;
    void onExit() override;
    void reloadViewModel();

private:
    void renderThanhTienTrinh();
    void renderBuoc1ChonCoSo();
    void renderTheCumSan(const VenueFacilityRecord& facility, int fieldCount, long long lowestPrice);
    void renderBuoc2ChonSan();
    void renderBuoc3ChonNgayVaKhungGio();
    void renderBuoc4XacNhan();
    void renderPhieuDatSan();
    void reloadSlots();
    void timGoiY(const std::string& startTime);
    void renderGoiY();
    void chonGoiY(const SlotSuggestion& suggestion);
    void chonCoSo(const VenueFacilityRecord& facility);
    void capNhatTongTien();
    bool slotDangChon(const std::string& startTime) const;

    std::function<void()> onXemLichCuaToi_;
    int buocHienTai_ = 1;
    bool choPhep60Phut_ = true;
    bool choPhep90Phut_ = true;
    int loaiSanChon_ = 5;
    int thoiLuongChon_ = 60;
    std::string tuKhoaCoSo_;
    std::string facilityIdChon_;
    std::string tenCoSoChon_;
    std::string diaChiCoSoChon_;
    std::string ngayChon_;
    std::string maSanChon_;
    std::string tenSanChon_;
    std::string khungGioChon_;
    std::string loiChonCa_;
    std::string gioMuonDat_;  // khung đã kín mà khách vừa bấm
    std::string loiGoiY_;
    LinkedList<SlotSuggestion> danhSachGoiY_;
    long long giaGoc_ = 0;
    std::string maDonDaDat_;
    std::string loiTaiTaiDuLieu_;
    LinkedList<VenueFacilityRecord> danhSachCoSo_;
    LinkedList<VenueFieldRecord> danhSachSan_;
    LinkedList<VenueSlotRecord> danhSachKhungGioTrong_;
    LinkedList<VenueSlotRecord> cacCaDangChon_;
    std::map<std::string, int> soSanTheoCoSo_;
    std::map<std::string, long long> giaThapNhatTheoCoSo_;
    std::map<int, bool> loaiSanCoSan_;
};

}  // namespace GUI::Screens::Renter
