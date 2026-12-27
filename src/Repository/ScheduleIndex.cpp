#include "Repository/ScheduleIndex.h"

#include <iomanip>
#include <sstream>

#include "Core/DateTime.h"
#include "Booking/Booking.h"

ScheduleIndex::~ScheduleIndex() noexcept {
    clear();
}

bool ScheduleIndex::rebuild(
    const LinkedList<VenueBookingRecord>& bookings,
    const LinkedList<Tournament>& tournaments,
    std::string& error
) {
    ScheduleIndex rebuilt;
    for (auto* node = bookings.get_head(); node != nullptr; node = node->next) {
        const VenueBookingRecord& booking = node->data;
        if (Booking::textToStatus(booking.status) == BookingStatus::CANCELLED) {
            continue;
        }

        const std::string date = DateTime::toIsoDate(booking.date);
        if (date.empty()) {
            error = "	Ngày đặt sân không hợp lệ";
            return false;
        }
        const int start = minutes(booking.startTime);
        const int end = minutes(booking.endTime);
        if (start < 0 || end <= start) {
            error = "Khung giờ đặt sân không hợp lệ";
            return false;
        }
        if (!rebuilt.insertInterval(
                booking.fieldId, date, start, end, booking.bookingId)) {
            error = "Dữ liệu lịch đang có các khoảng thời gian bị chồng lấn.";
            return false;
        }
    }

    for (auto* node = tournaments.get_head();
         node != nullptr;
         node = node->next) {
        const Tournament& tournament = node->data;
        if (!reservesTime(tournament.getStatus())) {
            continue;
        }

        std::string firstDate = DateTime::toIsoDate(tournament.getStartDate());
        const std::string lastDate =
            DateTime::toIsoDate(tournament.getEndDate());
        if (firstDate.empty() || lastDate.empty() || firstDate > lastDate) {
            error = "Ngày tổ chức giải đấu không hợp lệ";
            return false;
        }

        int start = 0;
        int end = 0;
        if (!parseInterval(tournament.getTimeSlot(), start, end)) {
            error = "Khung giờ tổ chức giải đấu không hợp lệ";
            return false;
        }

        for (;;) {
            if (!rebuilt.insertInterval(
                    tournament.getRequestedFieldId(), firstDate,
                    start, end, tournament.getTournamentId())) {
                error = "Dữ liệu lịch đang có các khoảng thời gian bị chồng lấn.";
                return false;
            }
            if (firstDate == lastDate) {
                break;
            }
            if (!nextDate(firstDate)) {
                error = "Ngày tổ chức giải đấu không hợp lệ";
                return false;
            }
        }
    }

    swap(rebuilt);
    error.clear();
    return true;
}

bool ScheduleIndex::hasConflict(
    const std::string& fieldId,
    const std::string& date,
    int start,
    int end,
    std::string& conflictId
) const {
    conflictId.clear();
    if (start < 0 || end <= start) {
        return false;
    }

    const Tree* const* tree = trees_.find(makeKey(fieldId, date));
    if (tree == nullptr || *tree == nullptr) {
        return false;
    }
    const Tree::Entry* previous = (*tree)->findPrevious(end);
    if (previous == nullptr || previous->value.end <= start) {
        return false;
    }

    conflictId = previous->value.id;
    return true;
}

void ScheduleIndex::clear() noexcept {
    trees_.removeIf([](const Entry<std::string, Tree*>& entry) {
        delete entry.value;
        return true;
    });
}

void ScheduleIndex::swap(ScheduleIndex& other) noexcept {
    trees_.swap(other.trees_);
}

int ScheduleIndex::minutes(const std::string& time) {
    if (!DateTime::isValidTime(time)) {
        return -1;
    }
    return std::stoi(time.substr(0, 2)) * 60 +
           std::stoi(time.substr(3, 2));
}

bool ScheduleIndex::reservesTime(TournamentStatus status) noexcept {
    return status == TournamentStatus::CONFIRMED ||
           status == TournamentStatus::IN_PROGRESS ||
           status == TournamentStatus::FINISHED;
}

bool ScheduleIndex::parseInterval(
    const std::string& text,
    int& start,
    int& end
) {
    const std::size_t separator = text.find(" - ");
    if (separator == std::string::npos) {
        return false;
    }
    start = minutes(text.substr(0, separator));
    end = minutes(text.substr(separator + 3));
    return start >= 0 && end > start;
}

std::string ScheduleIndex::makeKey(const std::string& fieldId,
                                   const std::string& date) {
    return fieldId + "|" + date;
}

bool ScheduleIndex::nextDate(std::string& date) {
    if (!DateTime::isValidDate(date)) {
        return false;
    }

    // LÝ DO CHỌN: Tăng ngày thuần Gregorian, không phụ thuộc múi giờ; O(1).
    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));
    static const int daysInMonth[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int lastDay = daysInMonth[month - 1];
    if (month == 2 &&
        ((year % 400 == 0) || (year % 4 == 0 && year % 100 != 0))) {
        lastDay = 29;
    }

    if (day < lastDay) {
        ++day;
    } else if (month < 12) {
        day = 1;
        ++month;
    } else {
        if (year >= 9999) {
            return false;
        }
        day = 1;
        month = 1;
        ++year;
    }

    std::ostringstream output;
    output << std::setfill('0') << std::setw(4) << year << '-'
           << std::setw(2) << month << '-' << std::setw(2) << day;
    date = output.str();
    return true;
}

bool ScheduleIndex::insertInterval(
    const std::string& fieldId,
    const std::string& date,
    int start,
    int end,
    const std::string& id
) {
    const std::string key = makeKey(fieldId, date);
    // LÝ DO CHỌN: Cấp phát riêng để rehash HashTable không làm đổi địa chỉ cây.
    // Tra cứu khóa O(1) trung bình; chèn khoảng vào AVL O(log n).
    Tree** treeValue = trees_.find(key);
    Tree* tree = treeValue == nullptr ? nullptr : *treeValue;
    if (tree == nullptr) {
        if (treeValue == nullptr) {
            trees_.insert(key, static_cast<Tree*>(nullptr));
            treeValue = trees_.find(key);
        }
        if (treeValue == nullptr) {
            return false;
        }
        *treeValue = new Tree();
        tree = *treeValue;
    }

    const Tree::Entry* previous = tree->findPrevious(end);
    if (previous != nullptr && previous->value.end > start) {
        return false;
    }
    tree->insert(start, Interval{end, id});
    return true;
}

void ScheduleIndex::collectBusy(const std::string& fieldId,
                                const std::string& date,
                                LinkedList<Busy>& out) const {
    out.clear();
    Tree* tree = nullptr;
    if (!trees_.search(makeKey(fieldId, date), tree) || tree == nullptr) return;
    tree->forEachInOrder([&out](const Tree::Entry& entry) {
        out.push_back({entry.key, entry.value.end});
    });
}
