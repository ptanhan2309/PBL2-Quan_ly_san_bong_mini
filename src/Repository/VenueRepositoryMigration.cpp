#include "Core/DateTime.h"
#include "Service/AvailabilityService.h"
#include "Repository/VenueRepository.h"
#include "VenueRepositoryInternal.h"
#include <cstdio>
#include <filesystem>

bool VenueRepository::seedIfNeeded(std::string& error) const {
    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenuePriceRecord> prices;
    FileManager& manager = file_manager_;
    LinkedList<std::string> seedMarker;
    if (!loadFacilities(facilities, error) ||
        !loadFields(fields, error) ||
        !loadPrices(prices, error) ||
        !manager.readAllLines("data/venue_seeded.txt", seedMarker, error)) {
        return false;
    }

    bool pricesChanged = false;
    const bool seedInitialFields =
        fields.isEmpty() && seedMarker.isEmpty();
    for (auto* facilityNode = facilities.get_head();
         facilityNode != nullptr;
         facilityNode = facilityNode->next) {
        const VenueFacilityRecord& facility = facilityNode->data;
        if (!facility.active) continue;
        bool hasActiveField = false;
        for (auto* fieldNode = fields.get_head();
             fieldNode != nullptr;
             fieldNode = fieldNode->next) {
            if (fieldNode->data.facilityKey() == facility.facilityKey() &&
                fieldNode->data.status == 0) {
                hasActiveField = true;
            }
        }
        if (seedInitialFields) {
            for (const int size : {5, 7, 11}) {
                bool hasSize = false;
                for (auto* fieldNode = fields.get_head();
                     fieldNode != nullptr;
                     fieldNode = fieldNode->next) {
                    if (fieldNode->data.facilityKey() == facility.facilityKey() &&
                        fieldNode->data.size == size) {
                        hasSize = true;
                    }
                }
                if (hasSize) continue;
                VenueFieldRecord field;
                field.ownerId = facility.ownerId;
                field.facilityId = facility.facilityKey();
                field.size = size;
                field.name = "Sân " + std::to_string(size) + " người";
                field.fieldId = "F-" + facility.facilityKey() + "-" +
                    std::to_string(size);
                bool duplicate = true;
                int suffix = 1;
                while (duplicate) {
                    duplicate = coField(fields, field.fieldId);
                    if (duplicate) {
                        field.fieldId = "F-" + facility.facilityKey() + "-" +
                            std::to_string(size) + "-" + std::to_string(suffix++);
                    }
                }
                fields.push_back(field);
                hasActiveField = true;
            }
        }
        (void)hasActiveField; // Giá dự phòng sẵn cho sân bổ sung sau.

        for (const int size : {5, 7, 11}) {
            for (const int duration : {60, 90}) {
                const int opening = AvailabilityService::minutes(facility.openTime);
                const int closing = AvailabilityService::minutes(facility.closeTime);
                for (int minute = opening;
                     minute >= 0 && minute + duration <= closing;
                     minute += 30) {
                    const std::string start = DateTime::formatMinutes(minute);
                    bool exists = false;
                    for (auto* priceNode = prices.get_head();
                         priceNode != nullptr;
                         priceNode = priceNode->next) {
                        const VenuePriceRecord& price = priceNode->data;
                        if (price.facilityKey() == facility.facilityKey() &&
                            price.fieldSize == size &&
                            price.durationMinutes == duration &&
                            price.startTime == start) {
                            exists = true;
                            break;
                        }
                    }
                    if (exists) continue;
                    const bool peak = minute >= 17 * 60 && minute < 21 * 60;
                    long long base = static_cast<long long>(size) * 40000LL;
                    if (facility.ownerId != "US01") base += 50000LL;
                    VenuePriceRecord price;
                    price.ownerId = facility.ownerId;
                    price.facilityId = facility.facilityKey();
                    price.fieldSize = size;
                    price.durationMinutes = duration;
                    price.startTime = start;
                    price.priceVnd = (base + (peak ? base / 2 : 0)) *
                                     duration / 60;
                    for (auto* existing = prices.get_head(); existing; existing = existing->next) {
                        if (facility.facilityKey() != facility.ownerId && existing->data.facilityKey() == facility.facilityKey() &&
                            existing->data.fieldSize == size && existing->data.durationMinutes == duration) {
                            price.priceVnd = existing->data.priceVnd;
                            break;
                        }
                    }
                    prices.push_back(price);
                    pricesChanged = true;
                }
            }
        }
    }

    bool fieldsChanged = false;
    LinkedList<VenueFieldRecord> originalFields;
    if (!loadFields(originalFields, error)) return false;
    fieldsChanged = originalFields.size() != fields.size();
    if (fieldsChanged && !saveFields(fields, error)) return false;
    if ((pricesChanged || prices.isEmpty()) && !savePrices(prices, error)) {
        return false;
    }
    if (seedMarker.isEmpty()) {
        seedMarker.push_back("1");
        if (!manager.writeAllLines("data/venue_seeded.txt", seedMarker, error)) {
            return false;
        }
    }
    return true;
}

bool VenueRepository::migrateLegacyData(std::string& error) const {
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenueBookingRecord> bookings;
    if (!loadFields(fields, error) || !loadBookings(bookings, error)) return false;

    bool needsMigration = false;
    FileManager& manager = file_manager_;
    LinkedList<std::string> fieldLines;
    LinkedList<std::string> bookingLines;
    if (!manager.readAllLines("data/fields.txt", fieldLines, error) ||
        !manager.readAllLines("data/bookings.txt", bookingLines, error)) {
        return false;
    }
    for (auto* node = fieldLines.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        const auto* status = truongTai(parts, 4);
        if (parts.size() != 6 && !(parts.size() == 7 && status &&
            (*status == "ACTIVE" || *status == "INACTIVE" || *status == "MAINTENANCE")))
            needsMigration = true;
    }
    for (auto* node = bookingLines.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        if (parts.size() != 12 && parts.size() != 13) needsMigration = true;
    }
    if (!needsMigration) return true;

    LinkedList<VenueFacilityRecord> facilities;
    if (!loadFacilities(facilities, error)) return false;
    const std::string defaultOwner = ownerMacDinh(facilities);
    if (defaultOwner.empty() && !bookings.isEmpty()) {
        error = "Không tìm thấy chủ sân mặc định để migrate dữ liệu cũ.";
        return false;
    }

    bookings.forEach([&](VenueBookingRecord& booking) {
        if (booking.ownerId.empty()) booking.ownerId = defaultOwner;
        if (booking.customerId == booking.customerPhone)
            booking.customerId = timCustomerIdTheoSDT(file_manager_, booking.customerPhone);
        ensureLegacyField(fields, booking.fieldId, booking.ownerId);
    });

    for (const char* source : {"data/reviews.txt", "data/tournaments.txt"}) {
        LinkedList<std::string> sourceLines;
        if (!manager.readAllLines(source, sourceLines, error)) return false;
        for (auto* node = sourceLines.get_head(); node != nullptr; node = node->next) {
            LinkedList<std::string> parts;
            tachTruong(node->data, parts);
            const int fieldIndex = std::string(source) == "data/reviews.txt" ? 3 : 6;
            const std::string* fieldId = truongTai(parts, fieldIndex);
            if (fieldId != nullptr)
                ensureLegacyField(fields, *fieldId, defaultOwner);
        }
    }

    fields.forEach([&](VenueFieldRecord& field) {
        if (field.ownerId.empty()) {
            field.ownerId = defaultOwner;
        }
    });

    for (const char* path : {"data/fields.txt", "data/bookings.txt"}) {
        std::error_code ec;
        const std::string backupPath = std::string(path) + ".bak";
        if (std::filesystem::exists(path, ec) &&
            !std::filesystem::exists(backupPath, ec)) {
            std::filesystem::copy_file(
                path,
                backupPath,
                std::filesystem::copy_options::none,
                ec
            );
            if (ec) {
                error = "Không thể sao lưu dữ liệu cũ: " + std::string(path);
                return false;
            }
        }
    }
    return saveFields(fields, error) && saveBookings(bookings, error);
}
