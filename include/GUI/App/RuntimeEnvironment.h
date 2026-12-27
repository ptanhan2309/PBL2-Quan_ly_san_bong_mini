#pragma once

#include <filesystem>
#include <string>

namespace GUI::App::Runtime {

// LÝ DO CHỌN: Một nơi duy nhất xác định thư mục gốc và chuẩn hóa CWD trước khi
// khởi tạo Facade; các Repository vẫn dùng đường dẫn tương đối như trước.
struct Environment {
    std::filesystem::path executable;
    std::filesystem::path root;
    std::filesystem::path data;
    std::filesystem::path legacyData;
    bool hasLegacyData = false;
};

std::filesystem::path executablePath(std::string& error);
bool resolve(const std::filesystem::path& exe, Environment& env, std::string& error);
bool prepare(const Environment& env, std::string& error);

// Nhật ký chỉ ghi thông tin chẩn đoán, không chép nội dung các file dữ liệu.
class DataLock {
    void* handle_ = nullptr;
    int fd_ = -1;
public:
    DataLock() = default;
    DataLock(const DataLock&) = delete;
    DataLock& operator=(const DataLock&) = delete;
    ~DataLock();
    bool acquire(const Environment& env, std::string& error);
};
void configureLog(const Environment& env);
void log(const char* level, const std::string& message) noexcept;
std::filesystem::path logPath();
void fatal(const std::string& message) noexcept;

// Sao lưu cả hai bản, đối chiếu từng file, không bao giờ tự xóa/hợp nhất dữ liệu.
bool auditLegacyData(const Environment& env, std::filesystem::path& report,
                     std::string& error);

}  // namespace GUI::App::Runtime
