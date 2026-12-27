#include "Repository/VenueRepository.h"
#include "Storage/FileManager.h"
#include <filesystem>

namespace {
const char* const paths[] = {"data/fields.txt", "data/prices.txt", "data/facilities.txt"};
const char* const journal = "data/facility-create.pending";
std::string backup(const std::string& path) { return path + ".facility-create.bak"; }
bool removeFile(const std::string& path, std::string& error) {
    std::error_code ec;
    std::filesystem::remove(path, ec);
    if (ec) { error = "Không thể dọn file " + path + ": " + ec.message(); return false; }
    return true;
}
}

bool VenueRepository::recoverFacilityCreation(std::string& error) const {
    LinkedList<std::string> lines;
    const auto status = file_manager_.readAllLinesWithStatus(journal, lines, error);
    if (status == FileReadStatus::NotFound) return true;
    if (status == FileReadStatus::Error) return false;
    if (lines.size() != 3) { error = "Nhật ký khởi tạo cơ sở không hợp lệ."; return false; }
    // LÝ DO CHỌN: đường dẫn cố định; nhật ký chỉ giữ trạng thái tồn tại ban đầu.
    auto* n = lines.get_head();
    for (const char* path : paths) {
        if (n->data != "0" && n->data != "1") { error = "Nhật ký khởi tạo cơ sở bị hỏng."; return false; }
        if (n->data == "1") {
            LinkedList<std::string> data;
            if (file_manager_.readAllLinesWithStatus(backup(path), data, error) != FileReadStatus::Loaded) {
                error = "Thiếu bản sao phục hồi: " + backup(path); return false;
            }
        }
        n = n->next;
    }
    n = lines.get_head();
    for (const char* path : paths) {
        if (n->data == "1") {
            if (!file_manager_.restoreFile(backup(path), path, error)) return false;
        } else if (n->data == "0") {
            if (!removeFile(path, error)) return false;
        } else { error = "Nhật ký khởi tạo cơ sở bị hỏng."; return false; }
        n = n->next;
    }
    return removeFile(journal, error);
}

bool VenueRepository::commitFacilityCreation(const LinkedList<VenueFacilityRecord>& facilities,
                                             const LinkedList<VenueFieldRecord>& fields,
                                             const LinkedList<VenuePriceRecord>& prices,
                                             std::string& error) const {
    // Không bắt đầu giao dịch mới khi giao dịch cũ chưa được phục hồi.
    LinkedList<std::string> pending;
    if (file_manager_.readAllLinesWithStatus(journal, pending, error) != FileReadStatus::NotFound) {
        if (error.empty()) error = "Còn giao dịch tạo cơ sở chưa kết thúc. Hãy khởi động lại.";
        return false;
    }
    LinkedList<std::string> flags;
    for (const char* path : paths) {
        std::error_code ec;
        const bool exists = std::filesystem::exists(path, ec);
        if (ec) { error = "Không kiểm tra được file dữ liệu: " + std::string(path); return false; }
        if (exists && !file_manager_.backupFile(path, backup(path), error)) return false;
        flags.push_back(exists ? "1" : "0");
    }
    if (!file_manager_.writeAllLines(journal, flags, error)) return false;
    if (saveFields(fields, error) && savePrices(prices, error) &&
        saveFacilities(facilities, error) && removeFile(journal, error)) return true;
    std::string rollback;
    if (!recoverFacilityCreation(rollback)) error += " | Lỗi phục hồi: " + rollback;
    return false;
}
