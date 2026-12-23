#pragma once

#include "Repository/VenueRepository.h"
#include "Storage/FileManager.h"
#include <sstream>
#include <stdexcept>

namespace {

inline void tachTruong(const std::string& line, LinkedList<std::string>& fields) {
    fields.clear();
    std::istringstream input(line);
    std::string value;
    while (std::getline(input, value, '|')) {
        fields.push_back(value);
    }
    if (!line.empty() && line.back() == '|') {
        fields.push_back("");
    }
}

inline const std::string* truongTai(const LinkedList<std::string>& fields, int index) {
    auto* node = fields.get_head();
    while (node != nullptr && index > 0) {
        node = node->next;
        --index;
    }
    return node == nullptr ? nullptr : &node->data;
}

inline int loaiSanTuMa(const std::string& fieldId);

inline bool parseSo(const std::string& value, long long& result) {
    try {
        size_t read = 0;
        result = std::stoll(value, &read);
        return read == value.size();
    } catch (const std::invalid_argument&) {
        return false;
    } catch (const std::out_of_range&) {
        return false;
    }
}

inline std::string ownerMacDinh(const LinkedList<VenueFacilityRecord>& facilities) {
    for (auto* node = facilities.get_head(); node != nullptr; node = node->next) {
        if (node->data.ownerId == "US01") {
            return node->data.ownerId;
        }
    }
    auto* head = facilities.get_head();
    return head == nullptr ? std::string() : head->data.ownerId;
}

inline bool coField(const LinkedList<VenueFieldRecord>& fields,
             const std::string& fieldId) {
    for (auto* node = fields.get_head(); node != nullptr; node = node->next) {
        if (node->data.fieldId == fieldId) {
            return true;
        }
    }
    return false;
}

inline void ensureLegacyField(LinkedList<VenueFieldRecord>& fields,
                       const std::string& fieldId,
                       const std::string& ownerId) {
    if (fieldId.empty() || ownerId.empty() || coField(fields, fieldId)) return;
    VenueFieldRecord field;
    field.fieldId = fieldId;
    field.ownerId = ownerId;
    field.name = "Sân lịch sử " + fieldId;
    field.size = loaiSanTuMa(fieldId);
    field.status = 1;
    field.rules = "Sân lịch sử đã migrate, không nhận lượt đặt mới.";
    fields.push_back(field);
}

inline std::string timCustomerIdTheoSDT(FileManager& manager, const std::string& phone) {
    LinkedList<std::string> accounts;
    std::string ignoredError;
    if (!manager.readAllLines("data/accounts.txt", accounts, ignoredError)) {
        return phone;
    }
    for (auto* node = accounts.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        const std::string* kind = truongTai(parts, 0);
        const std::string* id = truongTai(parts, 1);
        const std::string* accountPhone = truongTai(parts, 5);
        if (kind != nullptr && *kind == "CUSTOMER" && id != nullptr &&
            accountPhone != nullptr && *accountPhone == phone) {
            return *id;
        }
    }
    return phone;
}

inline int loaiSanTuMa(const std::string& fieldId) {
    if (fieldId.rfind("S11-", 0) == 0) return 11;
    if (fieldId.rfind("S7-", 0) == 0) return 7;
    return 5;
}

inline std::string tenTrangThai(int status) {
    if (status == 1) return "INACTIVE";
    if (status == 2) return "MAINTENANCE";
    return "ACTIVE";
}

inline bool atomicWrite(FileManager& manager, const std::string& path,
                 const LinkedList<std::string>& lines,
                 std::string& error) {
    // LÝ DO CHỌN: Duy trì bản .replace nhưng giao việc thay thế nguyên tử
    // cho FileManager để không xóa file chính trước khi thay thế thành công.
    return manager.writeAllLinesWithBackup(path, lines, path + ".replace", error);
}

}  // Kết thúc không gian tên ẩn danh
