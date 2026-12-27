#pragma once
#include "Core/Queue.h"
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>
#include "Account/Customer.h"
#include "Account/Owner.h"
#include "Account/User.h"
#include "Core/LinkedList.h"
#include "GUI/App/ScreenManager.h"
#include "GUI/Widgets/SlotGrid.h"
#include "Core/HashTable.h"
#include "Repository/AccountRepository.h"
#include "Repository/BookingRepository.h"
#include "Repository/CustomerRepository.h"
#include "Repository/FieldRepository.h"
#include "Repository/ReportRepository.h"
#include "Repository/TournamentRepository.h"
#include "Repository/VenueRepository.h"
#include "Service/AccountService.h"
#include "Service/BookingService.h"
#include "Service/CustomerService.h"
#include "Service/FieldService.h"
#include "Service/ReportService.h"
#include "Service/SuggestionService.h"
#include "Service/TournamentService.h"
#include "Service/VenueService.h"
#include "Storage/FileManager.h"
namespace GUI::App {
// LÝ DO CHỌN: Cấu trúc kết quả trả về chuẩn hóa cho mọi tác vụ nghiệp vụ
struct KetQua {
    bool ok = false;
    std::string loi;
};
template <typename T>
struct KetQuaDuLieu {
    bool ok = false;
    std::string loi;
    T duLieu{};
};
// Cấu trúc dữ liệu Sân bóng
struct SanBongInfo {
    std::string maSan;       // ví dụ: "S5-01", "S5-02", "S7-01", "S11-01"
    std::string ownerUserId;
    std::string tenSan;      // ví dụ: "Sân 5 số 01"
    int loaiSan = 5;         // 5, 7, 11 người
    long long giaThueGio = 0; // VNĐ / giờ
    bool dangBaoTri = false; // true: bảo trì, false: sẵn sàng
    std::string quyDinh;     // Quy định sử dụng sân
    std::string hinhAnh;     // Đường dẫn ảnh sân bóng do chủ sân upload
    std::string facilityId{};
    std::string tenCoSo{};
    bool coSoHoatDong = true;
    int fieldStatus = 0;
};
// Cấu trúc dữ liệu Khung giờ
struct KhungGioInfo {
    std::string id;
    std::string batDau;      // "06:00"
    std::string ketThuc;     // "07:30"
    bool laGioVang = false;  // 17:30 - 20:30
};
// Cấu trúc dữ liệu Đơn đặt sân
struct DonDatSanInfo {
    std::string maDon;
    std::string maSan;
    std::string ownerUserId;
    std::string customerId;
    std::string tenKhachHang;
    std::string sdt;
    std::string ngay;        // "dd/MM/yyyy"
    std::string khungGio;    // "17:30 - 19:00"
    int thoiLuongPhut = 90;
    long long giaTien = 0;
    std::string trangThai;   // "Đã xác nhận", "Đã hoàn thành", "Đã hủy"
    std::string gioBatDau;
    std::string facilityId{};
    std::string tenCoSo{};
    std::string gioKetThuc{}, lyDo{};
};
// Cấu trúc dữ liệu Khách hàng
struct KhachHangInfo {
    std::string id;
    std::string hoTen;
    std::string sdt;
    int soLanDat = 0;
    int soLanHuy = 0;
    int sapToi=0, choHoanThanh=0, khongDen=0;
};
// Cấu trúc Đánh giá nhận xét
struct DanhGiaInfo {
    std::string id;
    std::string tenKhach;
    std::string sdt;
    std::string maSan;
    int soSao = 5;
    std::string ngayGui;
    std::string noiDung;
};
// Trạng thái của giải đấu / sự kiện bóng đá
enum class TrangThaiGiaiDau {
    ChoDuyet,      // Đang chờ chủ sân phê duyệt yêu cầu
    DaDuyet,       // Đã phê duyệt, sẵn sàng tổ chức
    DangDienRa,    // Đang trong thời gian thi đấu
    DaKetThuc,     // Đã bế mạc kết thúc
    TuChoi,        // Bị từ chối (trùng lịch sân hoặc quy định)
    DaHuy,         // Đã hủy
    HetHan
};
// Cấu trúc dữ liệu Giải đấu / Sự kiện sân bóng
struct GiaiDauInfo {
    std::string maGiai;          // Ví dụ: "GD-01", "GD-02"
    std::string tenGiai;         // "Cúp Tứ Hùng Doanh Nghiệp IT"
    std::string tenKhachDat;     // "Trần Văn Thuê"
    std::string sdtKhach;        // "0909876543"
    std::string ngayBatDau;      // "20/10/2026" hoặc "2026-10-20"
    std::string ngayKetThuc;     // "25/10/2026" hoặc "2026-10-25"
    std::string maSan;           // "S7-01"
    std::string khungGio;        // "17:30 - 21:00"
    std::string moTa;            // Điều lệ và quy chế thi đấu
    std::string ghiChuTuChoi;    // Lý do từ chối nếu có
    TrangThaiGiaiDau trangThai = TrangThaiGiaiDau::ChoDuyet;
    long long giaThue=0;
    std::string requesterId{};
};
// LÝ DO CHỌN: Facade là lớp trung gian độc lập duy nhất giữa GUI và nghiệp vụ,
// chuyển tiếp báo cáo và thao tác quản lý mà không chứa phép tổng hợp của Dashboard.
class Facade {
public:
    static Facade& getInstance();
    // ==========================================
    // 1. KHỞI TẠO VÀ LƯU TRỮ DỮ LIỆU
    // ==========================================
    KetQua loadData();
    void refreshCache();
    KetQua saveData();

    // Tuong thich nguoc
    void napDuLieu() { loadData(); }
    void luuDuLieu() { saveData(); }
    void dongBoTuCacService() { refreshCache(); }
    // ==========================================
    // 2. XÁC THỰC & ĐĂNG KÝ
    // ==========================================
    KetQuaDuLieu<std::shared_ptr<User>> dangNhap(const std::string& sdt, const std::string& matKhau);
    KetQua dangKyNguoiThue(
        const std::string& hoTen,
        const std::string& sdt,
        const std::string& matKhau
    );
    KetQua dangKyChuSan(
        const std::string& hoTen,
        const std::string& sdt,
        const std::string& matKhau,
        const std::string& tenCoSo,
        const std::string& diaChi
    );
    bool kiemTraSDTDaTonTai(const std::string& sdt) const;
    void moManHinhChinhChoUser(User* user, ScreenManager& sm);
    // ==========================================
    // 3. THỐNG KÊ DASHBOARD CHỦ SÂN
    // ==========================================
    bool getBaoCaoDashboard(
        ReportDashboardMetrics& metrics,
        LinkedList<ReportRevenueDay>& doanhThuTheoNgay,
        LinkedList<ReportBookingRecord>& luotDatGanDay,
        std::string& error, const std::string& facilityId = ""
    ) const;
    std::vector<VenueFacilityRecord> getCoSoCuaChuSan() const;
    std::string getCoSoDangChon() const;
    bool chonCoSo(const std::string& id);
    KetQua taoCumSan(VenueFacilityRecord facility, const int (&counts)[3],
                     const long long (&rates)[3], const std::string& rules,
                     std::vector<std::string>& outFields);
    KetQua doiTrangThaiCoSo(bool active);
    bool getDanhSachCoSo(LinkedList<VenueFacilityRecord>& facilities,
                         std::string& error) const;
    bool getGiaThapNhatCoSo(const std::string& ownerId, long long& giaVnd,
                            std::string& error) const;
    bool getDanhSachSanTheoCoSo(const std::string& ownerId, int loaiSan,
                                  bool gomSanKhongNhanDat,
                                  LinkedList<VenueFieldRecord>& fields,
                                  std::string& error) const;
    bool goiYKhungGio(const SuggestionRequest& request,
                      LinkedList<SlotSuggestion>& suggestions,
                      std::string& err) const;
    bool getKhungGioSan(const std::string& fieldId, const std::string& ngay,
                        int thoiLuongPhut,
                        LinkedList<VenueSlotRecord>& slots,
                        std::string& error,
                        bool choPhepNgayQuaKhu = false) const;
    bool datSanTheoKhungGio(const VenueBookingRequest& request,
                            std::string& bookingId,
                            std::string& error);
    bool datNhieuKhungGio(const LinkedList<VenueBookingRequest>& requests,
                          LinkedList<std::string>& bookingIds,
                          std::string& error);
    bool capNhatGiaCoSo(int loaiSan, int thoiLuongPhut,
                        const std::string& gioBatDau, long long giaVnd,
                        std::string& error);
    // ==========================================
    // 4. QUẢN LÝ SÂN BÓNG (CRUD & WIZARD)
    // ==========================================
    std::vector<SanBongInfo> getDanhSachSanBong() const;
    std::vector<SanBongInfo> getDanhSachSanBongCuaChuSan(bool allFacilities = false) const;
    SanBongInfo* getSanBong(const std::string& maSan);
    KetQua taoNhieuSan(
        int loaiSan,
        int soLuong,
        const std::string& quyDinh,
        std::vector<std::string>& outMaSan
    );
    KetQua suaSanBong(const std::string& maSan, const std::string& tenSan, int loaiSan, int giaThue);
    KetQua setTrangThaiSan(const std::string& maSan,int status);
    KetQua savePriceBatch(const LinkedList<VenuePriceRecord>& changes);
    KetQua toggleBaoTriSan(const std::string& maSan);
    KetQua xoaSanBong(const std::string& maSan);
    KetQua uploadAnhSan(const std::string& maSan, const std::string& duongDanAnh);
    std::string getAnhSan(const std::string& maSan) const;
    // ==========================================
    // 5. KHUNG GIỜ VÀ GIÁ THUÊ MA TRẬN
    // ==========================================
    std::vector<KhungGioInfo> getDanhSachKhungGio(int duration = 0) const;
    KetQua sinhKhungGioTuDong(
        const std::string& gioMo,
        const std::string& gioDong,
        int buocPhut
    );
    long long getGiaMaTran(const std::string& khungGioStr, int loaiSan) const;
    KetQua capNhatGiaMaTran(
        const std::string& khungGioStr,
        int loaiSan,
        long long giaMoi,
        bool apDungTatCaCungLoai
    );
    std::map<std::pair<std::string, std::string>, Widgets::SlotInfo> getTinhTrangSlotTheoNgay(const std::string& ngay, int duration = 0);
    // ==========================================
    // 6. QUẢN LÝ KHÁCH HÀNG & ĐÁNH GIÁ
    // ==========================================
    // LÝ DO CHỌN HashTable: Tra cứu khách hàng theo SĐT trong O(1) thời gian trung bình
    std::vector<KhachHangInfo> getDanhSachKhachHang() const;
    std::vector<KhachHangInfo> getDanhSachKhachHangCuaChuSan(const std::string& facilityId = "") const;
    KhachHangInfo* timKhachHangTheoSDT(const std::string& sdt);
    // LÝ DO CHỌN LinkedList: Danh sách đánh giá mới nhất thêm vào đầu danh sách với O(1)
    std::vector<DanhGiaInfo> getDanhSachDanhGia() const;
    float getDiemTrungBinhToanCoSo() const;
    std::map<std::string, float> getDiemTrungBinhTungSan() const;
    // Lịch sử đặt/hủy và đánh giá của một khách hàng cụ thể
    std::vector<DonDatSanInfo> getLichSuDatCuaKhach(const std::string& sdt) const;
    std::vector<DanhGiaInfo> getDanhGiaCuaKhach(const std::string& sdt) const;
    // LÝ DO CHỌN: Chi tiết khách trong màn hình chủ sân chỉ gồm dữ liệu ở sân của chủ đó.
    std::vector<DonDatSanInfo> getLichSuDatCuaKhachCuaChuSan(const std::string& sdt, const std::string& facilityId = "") const;
    std::vector<DanhGiaInfo> getDanhGiaCuaKhachCuaChuSan(const std::string& sdt, const std::string& facilityId = "") const;
    // ==========================================
    // 7. QUẢN LÝ GIẢI ĐẤU & SỰ KIỆN SÂN BÓNG
    // ==========================================
    // LÝ DO CHỌN LinkedList: Danh sách giải đấu hỗ trợ duyệt tuần tự và thêm/xóa linh hoạt
    std::vector<GiaiDauInfo> getDanhSachGiaiDau() const;
    std::vector<GiaiDauInfo> getYeuCauGiaiDauChoDuyet() const;
    int getSoLuongYeuCauChoDuyet() const;
    GiaiDauInfo* getGiaiDau(const std::string& maGiai);
    // Duyệt giải đấu (Nghiệp vụ tự động kiểm tra trùng lịch sân bóng)
    KetQua duyetGiaiDau(const std::string& maGiai,long long price=0);
    KetQua rutYeuCauGiai(const std::string& id);
    // Từ chối yêu cầu tổ chức giải đấu
    KetQua tuChoiGiaiDau(const std::string& maGiai, const std::string& lyDo);
    // Tạo giải đấu mới thủ công
    KetQua taoGiaiDauThuCong(const GiaiDauInfo& giaiMoi);
    // Cập nhật / sửa thông tin giải đấu
    KetQua suaGiaiDau(const GiaiDauInfo& giaiCapNhat);
    // Hủy giải đấu
    KetQua huyGiaiDau(const std::string& maGiai);
    // ==========================================
    // 8. NGHIỆP VỤ DÀNH CHO NGƯỜI THUÊ SÂN
    // ==========================================
    int getSoLanHuyCuaKhach(const std::string& sdt) const;
    int getSoLanDatCuaKhach(const std::string& sdt) const;
    KetQua datNhieuCaMoi(const std::string& maSan, const std::string& sdtKhach,
                         const std::string& tenKhach, const std::string& ngay,
                         const LinkedList<std::string>& khungGio, int loaiSan,
                         std::string& outMaDon);
    // Hủy đơn đặt sân của khách
    KetQua huyDonDat(const std::string& maDon, const std::string& sdtKhach);
    std::vector<DonDatSanInfo> getDonDatCuaChuSan() const;
    KetQua xuLyDon(const std::string& id,bool noShow,const std::string& reason);
    KetQua xacNhanDaHoanThanhDon(const std::string& maDon);
    // Giải đấu do người thuê gửi yêu cầu
    std::vector<GiaiDauInfo> getGiaiDauCuaUser(const std::string& sdt) const;
    KetQua guiYeuCauTaoGiai(const GiaiDauInfo& giaiMoi);
    // Đánh giá của người thuê
    std::vector<SanBongInfo> getDanhSachSanDaThueXong(const std::string& sdt) const;
    KetQua guiHoacSuaDanhGia(
        const std::string& sdt,
        const std::string& tenKhach,
        const std::string& maSan,
        int soSao,
        const std::string& noiDung,
        const std::string& danhGiaId = ""
    );
    // Cập nhật thông tin cá nhân & Đổi mật khẩu
    KetQua capNhatThongTinUser(const std::string& sdt, const std::string& hoTenMoi);
    KetQua capNhatThongTinUser(const std::string& sdtCu, const std::string& hoTenMoi,
                               const std::string& sdtMoi);
    KetQua doiMatKhauUser(const std::string& sdt, const std::string& matKhauCu, const std::string& matKhauMoi);
private:
    Facade();
    ~Facade() = default;
    Facade(const Facade&) = delete;
    Facade& operator=(const Facade&) = delete;
    // Bộ thể hiện duy nhất của Repositories và Services
    FileManager file_manager_;
    AccountRepository account_repository_;
    VenueRepository venue_repository_;
    CustomerRepository customer_repository_;
    BookingRepository booking_repository_;
    ReportRepository report_repository_;
    TournamentRepository tournament_repository_;
    FieldRepository field_repository_;
    mutable AccountService account_service_;
    mutable VenueService venue_service_;
    mutable CustomerService customer_service_;
    mutable BookingService booking_service_;
    mutable ReportService report_service_;
    mutable TournamentService tournament_service_;
    mutable FieldService field_service_;
    std::map<std::string, std::string> mapAnhSan_;
    // LÝ DO CHỌN: Tra cứu bảng giá trong bộ nhớ để render không đọc file mỗi frame.
    std::map<std::tuple<std::string, int, int, std::string>, long long>
        giaMaTranCache_;
    bool loadAnhSan(std::string& error);
    bool saveAnhSan(std::string& error);
    // LÝ DO CHỌN: Toàn bộ dữ liệu nghiệp vụ do các Service/Repository quản lý và lưu bền vững.
    // Các vector bên dưới chỉ đóng vai trò bộ nhớ đệm hiển thị (ViewModel cache) chỉ-đọc cho ImGui,
    // tự động đồng bộ lại sau mỗi thao tác ghi, tuyệt đối không đọc file mỗi frame.
    LinkedList<std::shared_ptr<User>> danhSachUser_;
    bool daNapDuLieu_ = false;
    bool anhSanNapThanhCong_ = false;
    std::string loiNapDuLieu_;
    // Bộ nhớ quản lý sân bóng, khung giờ, bảng giá
    std::vector<SanBongInfo> danhSachSan_;
    std::vector<VenueFacilityRecord> facilitiesCache_;
    std::vector<DonDatSanInfo> danhSachDonDat_;
    // Bộ nhớ quản lý khách hàng và đánh giá
    std::vector<KhachHangInfo> danhSachKhachHang_;
    // LÝ DO CHỌN: HashTable lưu chỉ mục khách hàng theo SĐT để tra cứu siêu tốc O(1)
    HashTable<std::string, size_t> mapIndexKhachSDT_;
    std::vector<DanhGiaInfo> danhSachDanhGia_;
    // Bộ nhớ quản lý giải đấu & sự kiện
    std::vector<GiaiDauInfo> danhSachGiaiDau_;
    Queue<std::string> hangDoiChoDuyet_;  // Mã giải chờ duyệt, theo thứ tự gửi.
};
}  // namespace GUI::App


