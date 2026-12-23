#include "Repository/VenueRepository.h"
#include "Repository/VenueRepositoryInternal.h"

VenueRepository::VenueRepository(FileManager& fileManager)
    : file_manager_(fileManager) {}
bool VenueRepository::loadFacilities(
    LinkedList<VenueFacilityRecord>& records,
    std::string& error
) const {
    FileManager& manager = file_manager_;
    LinkedList<std::string> lines;
    if (!manager.readAllLines("data/accounts.txt", lines, error)) return false;
    records.clear();
    for (auto* node = lines.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        const std::string* kind = truongTai(parts, 0);
        if (kind == nullptr || *kind != "OWNER") continue;
        const std::string* ownerId = truongTai(parts, 1);
        const std::string* phone = truongTai(parts, 5);
        const std::string* name = truongTai(parts, 6);
        const std::string* address = truongTai(parts, 7);
        const std::string* open = truongTai(parts, 9);
        const std::string* close = truongTai(parts, 10);
        if (ownerId == nullptr || phone == nullptr || name == nullptr ||
            address == nullptr || open == nullptr || close == nullptr) {
            error = "Bản ghi chủ sân trong data/accounts.txt không hợp lệ.";
            return false;
        }
        VenueFacilityRecord record;
        record.ownerId = *ownerId;
        record.name = *name;
        record.address = *address;
        record.phone = *phone;
        record.openTime = *open;
        record.closeTime = *close;
        if (const std::string* enabled60 = truongTai(parts, 12)) {
            record.allows60Minutes = *enabled60 != "0";
        }
        if (const std::string* enabled90 = truongTai(parts, 13)) {
            record.allows90Minutes = *enabled90 != "0";
        }
        records.push_back(record);
    }
    return true;
}
bool VenueRepository::loadFields(
    LinkedList<VenueFieldRecord>& records,
    std::string& error
) const {
    FileManager& manager = file_manager_;
    LinkedList<std::string> lines;
    if (!manager.readAllLines("data/fields.txt", lines, error)) return false;
    records.clear();
    for (auto* node = lines.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        VenueFieldRecord field;
        long long size = 0;
        if (parts.size() == 6) {
            field.fieldId = *truongTai(parts, 0);
            field.ownerId = *truongTai(parts, 1);
            field.name = *truongTai(parts, 2);
            if (!parseSo(*truongTai(parts, 3), size)) {
                error = "Loại sân trong data/fields.txt không hợp lệ.";
                return false;
            }
            field.size = static_cast<int>(size);
            const std::string& status = *truongTai(parts, 4);
            field.status = status == "MAINTENANCE" ? 2 : (status == "INACTIVE" ? 1 : 0);
            field.rules = *truongTai(parts, 5);
        } else if (parts.size() == 7) {
            long long oldRate = 0;
            if (!parseSo(*truongTai(parts, 3), size) ||
                !parseSo(*truongTai(parts, 4), oldRate)) {
                error = "Bản ghi sân cũ trong data/fields.txt không hợp lệ.";
                return false;
            }
            field.fieldId = *truongTai(parts, 0);
            field.ownerId = *truongTai(parts, 1);
            field.name = *truongTai(parts, 2);
            field.size = static_cast<int>(size);
            field.status = *truongTai(parts, 5) == "1" ? 2 : 0;
            field.rules = *truongTai(parts, 6);
        } else {
            error = "Bản ghi sân trong data/fields.txt không đúng định dạng.";
            return false;
        }
        records.push_back(field);
    }
    return true;
}
bool VenueRepository::saveFields(
    const LinkedList<VenueFieldRecord>& records,
    std::string& error
) const {
    LinkedList<std::string> lines;
    for (auto* node = records.get_head(); node != nullptr; node = node->next) {
        const VenueFieldRecord& field = node->data;
        lines.push_back(
            FileManager::join(field.fieldId) + "|" +
            FileManager::join(field.ownerId) + "|" +
            FileManager::join(field.name) + "|" +
            std::to_string(field.size) + "|" +
            tenTrangThai(field.status) + "|" +
            FileManager::join(field.rules)
        );
    }
    return atomicWrite(file_manager_, "data/fields.txt", lines, error);
}
bool VenueRepository::loadPrices(
    LinkedList<VenuePriceRecord>& records,
    std::string& error
) const {
    FileManager& manager = file_manager_;
    LinkedList<std::string> lines;
    if (!manager.readAllLines("data/prices.txt", lines, error)) return false;
    records.clear();
    for (auto* node = lines.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        long long size = 0;
        long long duration = 0;
        long long price = 0;
        if (parts.size() != 5 ||
            !parseSo(*truongTai(parts, 1), size) ||
            !parseSo(*truongTai(parts, 2), duration) ||
            !parseSo(*truongTai(parts, 4), price)) {
            error = "Bản ghi giá trong data/prices.txt không hợp lệ.";
            return false;
        }
        VenuePriceRecord record;
        record.ownerId = *truongTai(parts, 0);
        record.fieldSize = static_cast<int>(size);
        record.durationMinutes = static_cast<int>(duration);
        record.startTime = *truongTai(parts, 3);
        record.priceVnd = price;
        records.push_back(record);
    }
    return true;
}
bool VenueRepository::savePrices(
    const LinkedList<VenuePriceRecord>& records,
    std::string& error
) const {
    LinkedList<std::string> lines;
    for (auto* node = records.get_head(); node != nullptr; node = node->next) {
        const VenuePriceRecord& price = node->data;
        lines.push_back(
            FileManager::join(price.ownerId) + "|" +
            std::to_string(price.fieldSize) + "|" +
            std::to_string(price.durationMinutes) + "|" +
            FileManager::join(price.startTime) + "|" +
            std::to_string(price.priceVnd)
        );
    }
    return atomicWrite(file_manager_, "data/prices.txt", lines, error);
}
bool VenueRepository::updateFacilityHours(
    const std::string& ownerId,
    const std::string& openTime,
    const std::string& closeTime,
    bool allows60Minutes,
    bool allows90Minutes,
    std::string& error
) const {
    FileManager& manager = file_manager_;
    LinkedList<std::string> accounts;
    if (!manager.readAllLines("data/accounts.txt", accounts, error)) return false;
    bool found = false;
    accounts.forEach([&](std::string& accountLine) {
        if (found) return;
        LinkedList<std::string> fields;
        tachTruong(accountLine, fields);
        const std::string* kind = truongTai(fields, 0);
        const std::string* id = truongTai(fields, 1);
        if (kind == nullptr || *kind != "OWNER" || id == nullptr ||
            *id != ownerId) {
            return;
        }
        LinkedList<std::string> updatedFields;
        const int lastIndex = fields.size() > 13 ? fields.size() - 1 : 13;
        auto* field = fields.get_head();
        for (int index = 0; index <= lastIndex; ++index) {
            const std::string* existing =
                field == nullptr ? nullptr : &field->data;
            if (field != nullptr) field = field->next;
            if (index == 9) updatedFields.push_back(openTime);
            else if (index == 10) updatedFields.push_back(closeTime);
            else if (index == 12) {
                updatedFields.push_back(allows60Minutes ? "1" : "0");
            } else if (index == 13) {
                updatedFields.push_back(allows90Minutes ? "1" : "0");
            } else if (existing != nullptr) {
                updatedFields.push_back(*existing);
            } else {
                updatedFields.push_back("");
            }
        }
        std::string line;
        bool first = true;
        for (auto* field = updatedFields.get_head(); field != nullptr; field = field->next) {
            if (!first) line += '|';
            line += FileManager::join(field->data);
            first = false;
        }
        accountLine = line;
        found = true;
    });
    if (!found) {
        error = "Không có quyền thay đổi giờ hoạt động của cơ sở này.";
        return false;
    }
    return atomicWrite(file_manager_, "data/accounts.txt", accounts, error);
}
bool VenueRepository::loadFieldImages(
    LinkedList<VenueFieldImageRecord>& records,
    std::string& error
) const {
    LinkedList<std::string> lines;
    const FileReadStatus status = file_manager_.readAllLinesWithStatus(
        "data/field_images.txt", lines, error
    );
    if (status == FileReadStatus::Error) return false;

    LinkedList<VenueFieldImageRecord> loaded;
    for (auto* node = lines.get_head(); node != nullptr; node = node->next) {
        if (node->data.empty() || node->data[0] == '#') continue;
        const std::size_t separator = node->data.find('|');
        if (separator == std::string::npos || separator == 0) {
            error = "Bản ghi ảnh sân trong data/field_images.txt không hợp lệ.";
            return false;
        }
        loaded.push_back({node->data.substr(0, separator),
                          node->data.substr(separator + 1)});
    }
    records = std::move(loaded);
    return true;
}
bool VenueRepository::saveFieldImages(
    const LinkedList<VenueFieldImageRecord>& records,
    std::string& error
) const {
    LinkedList<std::string> lines;
    for (auto* node = records.get_head(); node != nullptr; node = node->next) {
        if (node->data.fieldId.empty()) {
            error = "Mã sân lưu ảnh không được để trống.";
            return false;
        }
        lines.push_back(FileManager::join(node->data.fieldId) + "|" +
                        FileManager::join(node->data.path));
    }
    return file_manager_.writeAllLines("data/field_images.txt", lines, error);
}
