#include "GUI/App/RuntimeEnvironment.h"

#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace fs = std::filesystem;
using namespace GUI::App::Runtime;

namespace {
void write(const fs::path& path, const std::string& content) {
    fs::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary);
    out << content;
    assert(out.good());
}
std::string read(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    assert(in.good());
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
struct Fixture {
    fs::path original = fs::current_path();
    fs::path path = fs::temp_directory_path() / ("PBL2 runtime test " +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ~Fixture() {
        std::error_code ec;
        fs::current_path(original, ec);
        fs::remove_all(path, ec);
    }
};
}

int main() {
    Fixture fixture;
    const auto root = fixture.path / fs::u8path(u8"Dự án PBL2");
    const auto other = fixture.path / "outside";
    fs::create_directories(other);
    const auto exe = root / "build" / "QuanLySanBong_GUI.exe";
    write(exe, "fixture");
    write(root / "Makefile", "fixture");
    write(root / "src/main_gui.cpp", "fixture");
    for (const char* file : {"accounts.txt", "bookings.txt", "customers.txt", "fields.txt",
            "matches.txt", "prices.txt", "recorded_bookings.txt", "reviews.txt", "teams.txt",
            "tournaments.txt", "venue_seeded.txt"})
        write(root / "data" / file, std::string(file) + "\n");
    write(root / "build/data/accounts.txt", "DIFFERENT\n");
    write(root / "build/data/customers.txt", "customers.txt\n");
    write(root / "build/data/extra.txt", "LEGACY ONLY\n");
    const auto absoluteRoot = fs::canonical(root);
    std::string error;
    Environment env;
    assert(!executablePath(error).empty());

    // Mô phỏng CMD, Makefile/VS Code và Explorer khi mở cùng EXE từ vị trí khác nhau.
    for (const auto& cwd : {root, root / "build", other}) {
        fs::current_path(cwd);
        assert(resolve(exe, env, error));
        assert(env.root == absoluteRoot && env.hasLegacyData);
        assert(prepare(env, error));
        assert(fs::current_path() == absoluteRoot);
        assert(read("data/accounts.txt") == "accounts.txt\n");
        assert(read(root / "build/data/accounts.txt") == "DIFFERENT\n");
    }
    assert(!fs::exists(other / "data"));

    // Khóa dữ liệu ngăn hai phiên cùng ghi; tự giải phóng khi phiên kết thúc.
    {
        DataLock first, second;
        assert(first.acquire(env, error));
        assert(!second.acquire(env, error));
    }
    { DataLock next; assert(next.acquire(env, error)); }

    configureLog(env);
    log("INFO", "runtime-test-event");
    assert(logPath() == absoluteRoot / "application.log");
    assert(read(logPath()).find("runtime-test-event") != std::string::npos);

    // Ngay cả khi build/data có sẵn, không dùng nó khi thư mục data chính bị mất.
    fs::rename(root / "data", root / "data-saved");
    fs::current_path(other);
    assert(resolve(exe, env, error));
    assert(!prepare(env, error));
    assert(!fs::exists(root / "data") && fs::current_path() == fs::canonical(other));
    fs::rename(root / "data-saved", root / "data");

    // Không tự sinh file thiết yếu bị thiếu, không chuyển CWD khi preflight lỗi.
    fs::remove(root / "data/bookings.txt");
    assert(!prepare(env, error));
    assert(!fs::exists(root / "data/bookings.txt"));
    assert(fs::current_path() == fs::canonical(other));
    write(root / "data/bookings.txt", "bookings.txt\n");
    assert(prepare(env, error));
    assert(!fs::exists(root / "assets")); // thiếu ảnh/icon/font không chặn preflight

    // EXE đặt sai dự án không được phép chọn dữ liệu ở CWD.
    const auto unrelated = other / "app.exe";
    write(unrelated, "fixture");
    Environment bad;
    assert(!resolve(unrelated, bad, error));
    assert(!prepare(bad, error));

    // Cả hai bản gốc được giữ nguyên; kiểm chứng bản sao và báo cáo 4 trạng thái.
    fs::path report;
    assert(auditLegacyData(env, report, error));
    const auto text = read(report);
    assert(text.find("DIFFERENT\taccounts.txt") != std::string::npos);
    assert(text.find("IDENTICAL\tcustomers.txt") != std::string::npos);
    assert(text.find("ONLY_LEGACY\textra.txt") != std::string::npos);
    assert(text.find("ONLY_OFFICIAL\tbookings.txt") != std::string::npos);
    assert(read(report.parent_path() / "official-data/accounts.txt") == read(root / "data/accounts.txt"));
    assert(read(report.parent_path() / "legacy-data/accounts.txt") == read(root / "build/data/accounts.txt"));
    assert(read(root / "data/accounts.txt") == "accounts.txt\n");
    assert(read(root / "build/data/accounts.txt") == "DIFFERENT\n");
    const auto firstReport = report;
    assert(auditLegacyData(env, report, error) && firstReport != report && fs::exists(firstReport));

    // Không tự tạo backup giả khi không có bộ dữ liệu cũ.
    fs::rename(root / "build/data", root / "build/data-retired");
    assert(!auditLegacyData(env, report, error));
    assert(!fs::exists(root / "build/data"));
    std::cout << "[PASS] Runtime: 3 CWD, Unicode path, missing data/files, invalid EXE, log, assets fallback preflight, verified backup and comparison.\n";
}
