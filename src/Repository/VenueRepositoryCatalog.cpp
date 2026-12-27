#include "Repository/VenueRepository.h"
#include "VenueRepositoryInternal.h"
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
        record.facilityId = *ownerId;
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
    // LÝ DO CHỌN: đọc cơ sở mặc định từ tài khoản cũ, sau đó áp dụng cấu hình
    // độc lập đã lưu; đăng ký tài khoản mới vẫn tự có cơ sở mặc định.
    LinkedList<std::string> saved;
    if (manager.readAllLinesWithStatus("data/facilities.txt", saved, error) ==
        FileReadStatus::Error) return false;
    LinkedList<std::string> seen;
    for (auto* n = saved.get_head(); n; n = n->next) {
        LinkedList<std::string> p;
        tachTruong(n->data, p);
        if (p.size() != 10) { error = "Dữ liệu facilities.txt không đúng định dạng."; return false; }
        VenueFacilityRecord f;
        f.facilityId = *truongTai(p, 0); f.ownerId = *truongTai(p, 1);
        f.name = *truongTai(p, 2); f.address = *truongTai(p, 3);
        f.phone = *truongTai(p, 4); f.openTime = *truongTai(p, 5);
        f.closeTime = *truongTai(p, 6);
        f.allows60Minutes = *truongTai(p, 7) == "1";
        f.allows90Minutes = *truongTai(p, 8) == "1";
        f.active = *truongTai(p, 9) == "1";
        if (f.facilityId.empty() || seen.findIf([&](const std::string& id){ return id == f.facilityId; }) ||
            !records.findIf([&](const VenueFacilityRecord& r){ return r.ownerId == f.ownerId; })) {
            error = "Mã cơ sở bị trùng hoặc chủ sở hữu không hợp lệ."; return false;
        }
        seen.push_back(f.facilityId);
        auto* existing = records.findIf([&](const VenueFacilityRecord& r){ return r.facilityKey() == f.facilityId; });
        if (existing) {
            if (existing->ownerId != f.ownerId) { error = "Sai chủ sở hữu cơ sở."; return false; }
            *existing = f;
        } else records.push_back(f);
    }
    return true;
}
bool VenueRepository::ensureFacilityCatalog(const LinkedList<VenueFacilityRecord>& records,
                                            std::string& error) const {
    LinkedList<std::string> lines;
    const auto status = file_manager_.readAllLinesWithStatus("data/facilities.txt", lines, error);
    if (status == FileReadStatus::Error) return false;
    if (status == FileReadStatus::Loaded) return true;
    return saveFacilities(records, error);
}
bool VenueRepository::saveFacilities(const LinkedList<VenueFacilityRecord>& records,
                                    std::string& error) const {
    LinkedList<std::string> lines;
    for (auto* n = records.get_head(); n; n = n->next) {
        const auto& f = n->data;
        lines.push_back(FileManager::join(f.facilityKey()) + "|" +
            FileManager::join(f.ownerId) + "|" + FileManager::join(f.name) + "|" +
            FileManager::join(f.address) + "|" + FileManager::join(f.phone) + "|" +
            FileManager::join(f.openTime) + "|" + FileManager::join(f.closeTime) + "|" +
            (f.allows60Minutes ? "1" : "0") + "|" +
            (f.allows90Minutes ? "1" : "0") + "|" + (f.active ? "1" : "0"));
    }
    return atomicWrite(file_manager_, "data/facilities.txt", lines, error);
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
        const auto* statusColumn = truongTai(parts, 4);
        const bool newFormat = parts.size() == 7 && statusColumn &&
            (*statusColumn == "ACTIVE" || *statusColumn == "INACTIVE" || *statusColumn == "MAINTENANCE");
        if (parts.size() == 6 || newFormat) {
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
            if (newFormat) field.facilityId = *truongTai(parts, 6);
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
        if (field.facilityId.empty()) field.facilityId = field.ownerId;
        records.push_back(field);
    }
    return true;
}
bool VenueRepository::loadUsedFieldIds(LinkedList<std::string>& ids, std::string& error) const {
    auto status = file_manager_.readAllLinesWithStatus("data/field_ids.txt",ids,error);
    if (status == FileReadStatus::Error) return false;
    LinkedList<VenueFieldRecord> fields;
    if (!loadFields(fields,error)) return false;
    for (auto* n=fields.get_head();n;n=n->next)
        if (!ids.findIf([&](const auto& id){return id==n->data.fieldId;})) ids.push_back(n->data.fieldId);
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
            FileManager::join(field.rules) + "|" + FileManager::join(field.facilityKey())
        );
    }
    LinkedList<std::string> ids;
    if (!loadUsedFieldIds(ids,error)) return false;
    // LÝ DO CHỌN: giữ vĩnh viễn mã đã cấp; giao dịch thất bại có thể tạo khoảng trống nhưng không tái dùng mã.
    for (auto* n=records.get_head();n;n=n->next)
        if (!ids.findIf([&](const auto& id){return id==n->data.fieldId;})) ids.push_back(n->data.fieldId);
    if (!file_manager_.writeAllLines("data/field_ids.txt",ids,error)) return false;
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
        if ((parts.size() != 5 && parts.size() != 6) ||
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
        record.facilityId = parts.size() == 6 ? *truongTai(parts, 5) : record.ownerId;
        if (record.facilityId.empty()) record.facilityId = record.ownerId;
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
            std::to_string(price.priceVnd) + "|" + FileManager::join(price.facilityKey())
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
    LinkedList<VenueFacilityRecord> facilities;
    if (!loadFacilities(facilities, error)) return false;
    auto* f = facilities.findIf([&](const VenueFacilityRecord& r){ return r.facilityKey() == ownerId; });
    if (!f) { error = "Không tìm thấy cơ sở."; return false; }
    f->openTime = openTime; f->closeTime = closeTime;
    f->allows60Minutes = allows60Minutes; f->allows90Minutes = allows90Minutes;
    return saveFacilities(facilities, error);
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

bool VenueRepository::hasFieldReview(const std::string& fieldId, bool& found, std::string& error) const {
    found = false;
    LinkedList<std::string> lines;
    if (!file_manager_.readAllLines("data/reviews.txt", lines, error)) return false;
    for (auto* n=lines.get_head(); n; n=n->next) {
        LinkedList<std::string> fields;
        tachTruong(n->data, fields);
        const auto* id=truongTai(fields,3);
        if (id && *id==fieldId) { found=true; break; }
    }
    return true;
}
