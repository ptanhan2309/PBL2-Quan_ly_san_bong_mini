#include "GUI/App/RuntimeEnvironment.h"

#include <array>
#include <algorithm>
#include <cstdint>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#ifndef _WIN32
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace GUI::App::Runtime {
namespace fs = std::filesystem;
namespace {
fs::path s_logPath;
const std::array<const char*, 11> required = {
    "accounts.txt", "bookings.txt", "customers.txt", "fields.txt", "matches.txt",
    "prices.txt", "recorded_bookings.txt", "reviews.txt", "teams.txt",
    "tournaments.txt", "venue_seeded.txt"
};

bool isProject(const fs::path& path) {
    std::error_code ec;
    // Không dùng data/ làm dấu hiệu nhận diện: nếu bị mất, không được chọn sẵn build/data/.
    return fs::is_regular_file(path / "Makefile", ec) &&
           fs::is_regular_file(path / "src" / "main_gui.cpp", ec);
}

std::string name(const fs::path& path) { return path.u8string(); }

bool regularNonLink(const fs::path& path) {
    std::error_code ec;
    return fs::is_regular_file(fs::symlink_status(path, ec)) && !ec;
}

using FileMap = std::map<fs::path, fs::path>;
bool collectFiles(const fs::path& directory, FileMap& out, std::string& error) {
    std::error_code ec;
    if (!fs::is_directory(fs::symlink_status(directory, ec)) || ec) {
        error = u8"Không thể đọc thư mục sao lưu: " + name(directory);
        return false;
    }
    for (fs::recursive_directory_iterator it(directory, ec), end; !ec && it != end; it.increment(ec)) {
        const auto status = it->symlink_status(ec);
        if (ec) break;
        if (fs::is_directory(status)) continue;
        if (!fs::is_regular_file(status)) {
            error = u8"Từ chối sao lưu liên kết hoặc file đặc biệt: " + name(it->path());
            return false;
        }
        out.emplace(it->path().lexically_relative(directory), it->path());
    }
    if (ec) {
        error = u8"Không thể liệt kê thư mục: " + name(directory) + ": " + ec.message();
        return false;
    }
    return true;
}

// Phân biệt lỗi đọc và khác nội dung; không dùng thời gian sửa đổi để kết luận giống nhau.
bool equalBytes(const fs::path& a, const fs::path& b, bool& equal, std::string& error) {
    std::ifstream left(a, std::ios::binary), right(b, std::ios::binary);
    if (!left || !right) {
        error = u8"Không thể đọc file đối chiếu: " + name(a.filename());
        return false;
    }
    std::array<char, 16384> x{}, y{};
    equal = true;
    do {
        left.read(x.data(), x.size());
        right.read(y.data(), y.size());
        if (left.bad() || right.bad() || (left.fail() && !left.eof()) || (right.fail() && !right.eof())) {
            error = u8"Lỗi I/O khi đối chiếu file: " + name(a.filename());
            return false;
        }
        if (left.gcount() != right.gcount() ||
                !std::equal(x.begin(), x.begin() + left.gcount(), y.begin())) {
            equal = false;
            return true;
        }
    } while (!left.eof() || !right.eof());
    return true;
}

bool copyVerified(const FileMap& files, const fs::path& destination, std::string& error) {
    std::error_code ec;
    fs::create_directories(destination, ec);
    if (ec) { error = ec.message(); return false; }
    for (const auto& item : files) {
        const fs::path target = destination / item.first;
        fs::create_directories(target.parent_path(), ec);
        if (ec) { error = ec.message(); return false; }
        if (!fs::copy_file(item.second, target, fs::copy_options::none, ec) || ec) {
            error = u8"Không thể sao lưu: " + name(item.first) + ": " + ec.message();
            return false;
        }
        bool equal = false;
        if (!equalBytes(item.second, target, equal, error)) return false;
        if (!equal) { error = u8"Bản sao chưa khớp với nguồn: " + name(item.first); return false; }
    }
    return true;
}

#ifdef _WIN32
std::wstring wide(const std::string& text) {
    if (text.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (size <= 0) return L"Application error. See application.log.";
    std::wstring result(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size);
    return result;
}
#endif
}  // namespace

fs::path executablePath(std::string& error) {
    error.clear();
    std::error_code ec;
#ifdef _WIN32
    std::vector<wchar_t> buffer(512);
    for (; buffer.size() <= 32768; buffer.resize(buffer.size() * 2)) {
        const DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (len == 0) break;
        if (len < buffer.size()) return fs::path(std::wstring(buffer.data(), len));
    }
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buffer(size);
    if (_NSGetExecutablePath(buffer.data(), &size) == 0) return fs::canonical(buffer.data(), ec);
#elif defined(__linux__)
    const auto path = fs::read_symlink("/proc/self/exe", ec);
    if (!ec && !path.empty()) return path;
#endif
    error = u8"Không xác định được đường dẫn file thực thi.";
    return {};
}

bool resolve(const fs::path& exe, Environment& env, std::string& error) {
    env = {};
    error.clear();
    std::error_code ec;
    // LÝ DO CHỌN: canonical lấy vị trí EXE thật thay vì dựa vào CWD của Explorer/IDE.
    env.executable = fs::canonical(exe, ec);
    if (exe.empty() || ec || !fs::is_regular_file(env.executable, ec)) {
        error = u8"Không xác định được file thực thi hợp lệ.";
        return false;
    }
    const fs::path dir = env.executable.parent_path();
    if (dir.filename() == "build" && isProject(dir.parent_path())) env.root = dir.parent_path();
    else if (isProject(dir)) env.root = dir;
    else {
        error = u8"Không tìm thấy thư mục gốc dự án cạnh EXE. Hãy giữ cấu trúc dự án và chạy EXE trong build/.";
        return false;
    }
    env.data = env.root / "data";
    env.legacyData = env.root / "build" / "data";
    env.hasLegacyData = fs::exists(env.legacyData, ec);
    if (ec) { error = u8"Không thể kiểm tra build/data: " + ec.message(); return false; }
    return true;
}

bool prepare(const Environment& env, std::string& error) {
    error.clear();
    std::error_code ec;
    if (env.root.empty() || !isProject(env.root)) {
        error = u8"Thư mục gốc dự án không hợp lệ.";
        return false;
    }
    if (!fs::is_directory(fs::symlink_status(env.data, ec)) || ec) {
        error = u8"Thiếu hoặc không thể truy cập thư mục dữ liệu chính thức: " + name(env.data) +
                u8". Ứng dụng không tạo dữ liệu thay thế.";
        return false;
    }
    // Không cho quá trình seed/migrate chạy nếu bộ dữ liệu chính thiếu file thiết yếu.
    for (const char* file : required) {
        const fs::path path = env.data / file;
        if (!regularNonLink(path) || !std::ifstream(path, std::ios::binary)) {
            error = u8"Thiếu hoặc không đọc được file dữ liệu bắt buộc: " + name(path) +
                    u8". Hãy khôi phục từ bản sao lưu; không tự tạo file mới.";
            return false;
        }
    }
    fs::current_path(env.root, ec);
    if (ec) {
        error = u8"Không thể chuyển về thư mục gốc: " + ec.message();
        return false;
    }
    return true;
}

void configureLog(const Environment& env) {
    s_logPath.clear();
    std::error_code ec;
    std::vector<fs::path> destinations;
    if (!env.root.empty()) destinations.push_back(env.root / "application.log");
    if (!env.executable.empty()) destinations.push_back(env.executable.parent_path() / "application.log");
    const fs::path temp = fs::temp_directory_path(ec);
    if (!ec) destinations.push_back(temp / "PBL2-QuanLySanBong-application.log");
    for (const auto& candidate : destinations) {
        std::ofstream out(candidate, std::ios::app);
        if (out) { s_logPath = candidate; return; }
    }
}

fs::path logPath() { return s_logPath; }

void log(const char* level, const std::string& message) noexcept {
    try {
        // Không đọc/ghi log mỗi frame; chỉ ghi khi có sự kiện.
        const auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        std::string clean = message;
        for (char& c : clean) if (c == '\n' || c == '\r') c = ' ';
        std::cerr << "[" << level << "] " << clean << '\n';
        if (!s_logPath.empty()) {
            std::ofstream out(s_logPath, std::ios::app);
            if (out) out << now << " [" << level << "] " << clean << '\n';
        }
    } catch (...) {}
}

void fatal(const std::string& message) noexcept {
    log("ERROR", message);
#ifdef _WIN32
    try {
        std::string detail = message;
        detail += s_logPath.empty() ? u8"\nKhông thể ghi file log." : u8"\nNhật ký: " + name(s_logPath);
        // LÝ DO CHỌN: Hộp thoại lỗi hệ điều hành vẫn hiện nếu GLFW/ImGui chưa khởi tạo.
        MessageBoxW(nullptr, wide(detail).c_str(), L"PBL2 - Lỗi ứng dụng", MB_OK | MB_ICONERROR | MB_TASKMODAL);
    } catch (...) {}
#endif
}

bool auditLegacyData(const Environment& env, fs::path& report, std::string& error) {
    report.clear();
    error.clear();
    FileMap official, legacy;
    if (!collectFiles(env.data, official, error) || !collectFiles(env.legacyData, legacy, error)) return false;
    std::error_code ec;
    const fs::path backups = env.root / "build" / "data-backups";
    fs::create_directories(backups, ec);
    if (ec) { error = ec.message(); return false; }
    // Thư mục mới cho từng lần sao lưu, không ghi đè lần trước.
    const auto stamp = std::chrono::system_clock::now().time_since_epoch().count();
    const fs::path snapshot = backups / ("snapshot-" + std::to_string(stamp));
    if (!fs::create_directory(snapshot, ec) || ec) {
        error = u8"Không thể tạo bản sao lưu mới: " + ec.message();
        return false;
    }
    if (!copyVerified(official, snapshot / "official-data", error) ||
        !copyVerified(legacy, snapshot / "legacy-data", error)) {
        error += u8". Không xóa gì; bản sao chưa hoàn chỉnh tại " + name(snapshot);
        return false;
    }
    std::set<fs::path> all;
    for (const auto& item : official) all.insert(item.first);
    for (const auto& item : legacy) all.insert(item.first);
    const fs::path reportFile = snapshot / "comparison.txt";
    std::ofstream out(reportFile, std::ios::binary);
    if (!out) { error = u8"Không thể tạo báo cáo đối chiếu."; return false; }
    out << "PBL2 - So sanh hai ban sao da xac minh\n"
        << "Khong hop nhat, khong xoa du lieu goc.\n"
        << "OFFICIAL = data/; LEGACY = build/data/\n\n";
    for (const auto& relative : all) {
        const bool inOfficial = official.count(relative) != 0;
        const bool inLegacy = legacy.count(relative) != 0;
        if (!inLegacy) out << "ONLY_OFFICIAL";
        else if (!inOfficial) out << "ONLY_LEGACY";
        else {
            bool equal = false;
            if (!equalBytes(snapshot / "official-data" / relative, snapshot / "legacy-data" / relative, equal, error))
                return false;
            out << (equal ? "IDENTICAL" : "DIFFERENT");
        }
        out << '\t' << name(relative) << '\n';
    }
    out.close();
    if (!out) { error = u8"Không thể hoàn tất báo cáo đối chiếu."; return false; }
    report = reportFile;
    return true;
}

}  // namespace GUI::App::Runtime

namespace GUI::App::Runtime {
bool DataLock::acquire(const Environment& env, std::string& error) {
    // LÝ DO CHỌN: khóa tài nguyên do hệ điều hành quản lý, tự giải phóng khi tiến trình chết.
    auto path=env.data/".gui.lock";
#ifdef _WIN32
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (h!=INVALID_HANDLE_VALUE) {handle_=h;return true;}
#else
    fd_=::open(path.c_str(),O_CREAT|O_RDWR,0600);
    if (fd_>=0 && ::flock(fd_,LOCK_EX|LOCK_NB)==0) return true;
    if (fd_>=0) {::close(fd_);fd_=-1;}
#endif
    error="Dữ liệu đang được sử dụng bởi một phiên khác hoặc không thể khóa dữ liệu. Hãy đóng phiên cũ.";
    return false;
}
DataLock::~DataLock() {
#ifdef _WIN32
    if(handle_) CloseHandle(static_cast<HANDLE>(handle_));
#else
    if(fd_>=0) ::close(fd_);
#endif
}
}
