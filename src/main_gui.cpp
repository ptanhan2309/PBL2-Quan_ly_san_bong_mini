#include "GUI/App/Application.h"
#include "GUI/App/RuntimeEnvironment.h"

#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    using namespace GUI::App;
    Runtime::Environment env;
    std::string error;
    try {
        const auto executable = Runtime::executablePath(error);
        if (executable.empty() || !Runtime::resolve(executable, env, error)) {
            Runtime::configureLog(env);
            Runtime::fatal(error);
            return 1;
        }
        Runtime::configureLog(env);
        // LÝ DO CHỌN: Chế độ kiểm tra và sao lưu không tạo cửa sổ, không gọi Facade,
        // không ghi/xóa dữ liệu nghiệp vụ hoặc chạy seed.
        if (argc == 2 && std::string(argv[1]) == "--audit-data") {
            std::filesystem::path report;
            if (!Runtime::auditLegacyData(env, report, error)) {
                Runtime::fatal(error);
                return 1;
            }
            Runtime::log("INFO", u8"Đã sao lưu và đối chiếu hai bộ dữ liệu, không xóa gì.");
            std::cout << report.u8string() << '\n';
            return 0;
        }
        if (!Runtime::prepare(env, error)) {
            Runtime::fatal(error);
            return 1;
        }
        Runtime::log("INFO", "EXE: " + env.executable.u8string());
        Runtime::log("INFO", "Project: " + env.root.u8string());
        Runtime::log("INFO", "Data: " + env.data.u8string());
        if (argc == 2 && std::string(argv[1]) == "--check-runtime") {
            std::cout << "ROOT=" << env.root.u8string() << '\n'
                      << "DATA=" << env.data.u8string() << '\n'
                      << "LOG=" << Runtime::logPath().u8string() << '\n';
            return 0;
        }
        if (argc != 1) {
            Runtime::fatal(u8"Tham số không hợp lệ. Dùng --check-runtime hoặc --audit-data.");
            return 1;
        }

        Runtime::DataLock lock;
        if (!lock.acquire(env,error)) {Runtime::fatal(error);return 1;}
        Application application;
        if (!application.init()) return 1;
        if (env.hasLegacyData) application.warnLegacyData();
        return application.run() ? 0 : 1;
    } catch (const std::exception& e) {
        Runtime::fatal(u8"Lỗi ngoài dự kiến: " + std::string(e.what()));
    } catch (...) {
        Runtime::fatal(u8"Lỗi ngoài dự kiến khi khởi chạy.");
    }
    return 1;
}
