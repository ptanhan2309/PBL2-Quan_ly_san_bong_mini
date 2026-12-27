#include "Repository/VenueRepository.h"
#include "VenueRepositoryInternal.h"
#include "Repository/TournamentRepository.h"

bool VenueRepository::loadBookings(
    LinkedList<VenueBookingRecord>& records,
    std::string& error
) const {
    FileManager& manager = file_manager_;
    LinkedList<std::string> lines;
    if (!manager.readAllLines("data/bookings.txt", lines, error)) return false;
    records.clear();
    LinkedList<VenueFacilityRecord> facilities;
    if (!loadFacilities(facilities, error)) return false;
    const std::string defaultOwner = ownerMacDinh(facilities);

    for (auto* node = lines.get_head(); node != nullptr; node = node->next) {
        LinkedList<std::string> parts;
        tachTruong(node->data, parts);
        VenueBookingRecord booking;
        if (parts.size() == 12 || parts.size() == 13) {
            long long duration = 0;
            long long price = 0;
            if (!parseSo(*truongTai(parts, 9), duration) ||
                !parseSo(*truongTai(parts, 10), price)) {
                error = "Giá hoặc thời lượng trong data/bookings.txt không hợp lệ.";
                return false;
            }
            booking.bookingId = *truongTai(parts, 0);
            booking.fieldId = *truongTai(parts, 1);
            booking.ownerId = *truongTai(parts, 2);
            booking.customerId = *truongTai(parts, 3);
            booking.customerName = *truongTai(parts, 4);
            booking.customerPhone = *truongTai(parts, 5);
            booking.date = *truongTai(parts, 6);
            booking.startTime = *truongTai(parts, 7);
            booking.endTime = *truongTai(parts, 8);
            booking.durationMinutes = static_cast<int>(duration);
            booking.priceVnd = price;
            booking.status = *truongTai(parts, 11);
            if (parts.size() == 13) booking.reason = *truongTai(parts, 12);
        } else if (parts.size() == 8 || parts.size() == 9) {
            booking.bookingId = *truongTai(parts, 0);
            booking.fieldId = *truongTai(parts, 1);
            booking.customerName = *truongTai(parts, 2);
            booking.customerPhone = *truongTai(parts, 3);
            booking.date = *truongTai(parts, 4);
            const std::string time = *truongTai(parts, 5);
            const size_t separator = time.find('-');
            if (separator == std::string::npos) {
                error = "Khung giờ trong bản ghi đặt cũ không hợp lệ.";
                return false;
            }
            booking.startTime = time.substr(0, separator);
            booking.endTime = time.substr(separator + 1);
            long long price = 0;
            if (!parseSo(*truongTai(parts, 6), price)) {
                error = "Giá trong bản ghi đặt cũ không hợp lệ.";
                return false;
            }
            booking.priceVnd = price;
            booking.durationMinutes = 90;
            booking.status = *truongTai(parts, 7);
            booking.ownerId = parts.size() == 9
                ? *truongTai(parts, 8)
                : defaultOwner;
            booking.customerId = timCustomerIdTheoSDT(file_manager_, booking.customerPhone);
        } else {
            error = "Bản ghi đặt sân trong data/bookings.txt không đúng định dạng.";
            return false;
        }
        records.push_back(booking);
    }
    return true;
}
bool VenueRepository::saveBookings(
    const LinkedList<VenueBookingRecord>& records,
    std::string& error
) const {
    LinkedList<Tournament> tournaments;
    ScheduleIndex stagedSchedule;
    if (!loadTournaments(tournaments, error) ||
        !buildScheduleIndex(records, tournaments, stagedSchedule, error)) {
        return false;
    }

    LinkedList<std::string> lines;
    for (auto* node = records.get_head(); node != nullptr; node = node->next) {
        const VenueBookingRecord& booking = node->data;
        lines.push_back(
            FileManager::join(booking.bookingId) + "|" +
            FileManager::join(booking.fieldId) + "|" +
            FileManager::join(booking.ownerId) + "|" +
            FileManager::join(booking.customerId) + "|" +
            FileManager::join(booking.customerName) + "|" +
            FileManager::join(booking.customerPhone) + "|" +
            FileManager::join(booking.date) + "|" +
            FileManager::join(booking.startTime) + "|" +
            FileManager::join(booking.endTime) + "|" +
            std::to_string(booking.durationMinutes) + "|" +
            std::to_string(booking.priceVnd) + "|" +
            FileManager::join(booking.status) + "|" + FileManager::join(booking.reason)
        );
    }
    if (!atomicWrite(file_manager_, "data/bookings.txt", lines, error)) {
        return false;
    }
    installScheduleIndex(stagedSchedule);
    return true;
}

bool VenueRepository::buildScheduleIndex(
    const LinkedList<VenueBookingRecord>& bookings,
    const LinkedList<Tournament>& tournaments,
    ScheduleIndex& staged,
    std::string& error
) const {
    return staged.rebuild(bookings, tournaments, error);
}

void VenueRepository::installScheduleIndex(ScheduleIndex& staged) const noexcept {
    schedule_index_.swap(staged);
    schedule_index_ready_ = true;
}

bool VenueRepository::ensureScheduleIndex(std::string& error) const {
    if (!schedule_index_ready_) {
        LinkedList<VenueBookingRecord> bookings;
        LinkedList<Tournament> tournaments;
        ScheduleIndex staged;
        if (!loadBookings(bookings, error) ||
            !loadTournaments(tournaments, error) ||
            !buildScheduleIndex(bookings, tournaments, staged, error)) {
            return false;
        }
        installScheduleIndex(staged);
    }
    return true;
}

bool VenueRepository::getBusyIntervals(
    const std::string& fieldId,
    const std::string& date,
    LinkedList<ScheduleIndex::Busy>& out,
    std::string& error
) const {
    if (!ensureScheduleIndex(error)) return false;
    error.clear();
    schedule_index_.collectBusy(fieldId, date, out);
    return true;
}

bool VenueRepository::checkScheduleConflict(
    const std::string& fieldId,
    const std::string& date,
    int start,
    int end,
    bool& conflict,
    std::string& conflictId,
    std::string& error
) const {
    conflict = false;
    conflictId.clear();
    if (!ensureScheduleIndex(error)) return false;
    error.clear();
    conflict = schedule_index_.hasConflict(fieldId, date, start, end, conflictId);
    return true;
}

bool VenueRepository::loadTournaments(
    LinkedList<Tournament>& records,
    std::string& error
) const {
    return TournamentRepository(file_manager_, *this).loadAll(records, error);
}
