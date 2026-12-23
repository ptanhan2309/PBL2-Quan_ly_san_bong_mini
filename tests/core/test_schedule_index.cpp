#include <cassert>
#include <iostream>

#include "Core/DateTime.h"
#include "Repository/ScheduleIndex.h"
#include "Service/AvailabilityService.h"

namespace {

bool linearConflict(const LinkedList<VenueBookingRecord>& bookings,
                    const LinkedList<Tournament>& tournaments,
                    const std::string& field,
                    const std::string& date,
                    int start,
                    int end,
                    std::string& conflictId) {
    LinkedList<AvailabilityService::Interval> intervals;
    std::string error;
    assert(AvailabilityService::collectDay(
        bookings, tournaments, field, date, intervals, error));
    return AvailabilityService::hasConflict(
        intervals, start, end, conflictId);
}

unsigned int nextRandom(unsigned int& state) {
    state = state * 1664525u + 1013904223u;
    return state;
}

std::string formatTime(int minutes) {
    return DateTime::formatMinutes(minutes);
}

void testEmptyAndTouchingEdges() {
    std::cout << "  [RUN] testEmptyAndTouchingEdges...\n";
    LinkedList<VenueBookingRecord> bookings;
    LinkedList<Tournament> tournaments;
    ScheduleIndex index;
    std::string error;
    std::string conflictId;

    assert(index.rebuild(bookings, tournaments, error));
    assert(!index.hasConflict("F1", "2031-02-01", 480, 540, conflictId));

    bookings.push_back({
        "BK-1", "F1", "O1", "C1", "Khách", "0900000000",
        "2031-02-01", "08:00", "09:00", 60, 100000, "CONFIRMED"
    });
    bookings.push_back({
        "BK-2", "F1", "O1", "C2", "Khách", "0900000001",
        "2031-02-01", "09:00", "10:00", 60, 100000, "COMPLETED"
    });
    assert(index.rebuild(bookings, tournaments, error));
    assert(index.hasConflict("F1", "2031-02-01", 540, 600, conflictId));
    assert(!index.hasConflict("F1", "2031-02-01", 600, 660, conflictId));
    assert(index.hasConflict("F1", "2031-02-01", 539, 600, conflictId));
}

void testCancelledBookingCanBeRebooked() {
    std::cout << "  [RUN] testCancelledBookingCanBeRebooked...\n";
    LinkedList<VenueBookingRecord> bookings;
    LinkedList<Tournament> tournaments;
    ScheduleIndex index;
    std::string error;
    std::string conflictId;

    bookings.push_back({
        "BK-OLD", "F1", "O1", "C1", "Khách", "0900000000",
        "2031-02-01", "08:00", "09:00", 60, 100000, "CONFIRMED"
    });
    assert(index.rebuild(bookings, tournaments, error));
    assert(index.hasConflict("F1", "2031-02-01", 480, 540, conflictId));
    assert(conflictId == "BK-OLD");

    VenueBookingRecord* oldBooking = bookings.findIf(
        [](const VenueBookingRecord& booking) {
            return booking.bookingId == "BK-OLD";
        });
    assert(oldBooking != nullptr);
    oldBooking->status = u8"Đã hủy";
    assert(index.rebuild(bookings, tournaments, error));
    assert(!index.hasConflict("F1", "2031-02-01", 480, 540, conflictId));

    bookings.push_back({
        "BK-NEW", "F1", "O1", "C2", "Khách", "0900000001",
        "2031-02-01", "08:00", "09:00", 60, 100000, "CONFIRMED"
    });
    assert(index.rebuild(bookings, tournaments, error));
    assert(index.hasConflict("F1", "2031-02-01", 480, 540, conflictId));
    assert(conflictId == "BK-NEW");
}

void testMultiDayTournamentStatuses() {
    std::cout << "  [RUN] testMultiDayTournamentStatuses...\n";
    LinkedList<VenueBookingRecord> bookings;
    LinkedList<Tournament> tournaments;
    ScheduleIndex index;
    std::string error;
    std::string conflictId;

    tournaments.push_back(Tournament(
        "GD-A", "US01", "Giải nhiều ngày", "F1",
        "2031-02-02", "2031-02-04", "",
        TournamentStatus::CONFIRMED, "", "Chủ giải", "18:00 - 20:00"
    ));
    tournaments.push_back(Tournament(
        "GD-B", "US01", "Giải chờ", "F1",
        "2031-02-02", "2031-02-04", "",
        TournamentStatus::REQUESTED, "", "Chủ giải", "08:00 - 10:00"
    ));

    assert(index.rebuild(bookings, tournaments, error));
    for (const char* day : {"2031-02-02", "2031-02-03", "2031-02-04"}) {
        assert(index.hasConflict("F1", day, 1080, 1200, conflictId));
        assert(conflictId == "GD-A");
        assert(!index.hasConflict("F1", day, 480, 600, conflictId));
    }
    assert(!index.hasConflict("F1", "2031-02-05", 1080, 1200, conflictId));

    Tournament* tournament = tournaments.findIf(
        [](const Tournament& item) {
            return item.getTournamentId() == "GD-A";
        });
    assert(tournament != nullptr);
    tournament->cancel();
    assert(index.rebuild(bookings, tournaments, error));
    assert(!index.hasConflict("F1", "2031-02-03", 1080, 1200, conflictId));
}

void testRejectsOverlappingLoadedIntervals() {
    std::cout << "  [RUN] testRejectsOverlappingLoadedIntervals...\n";
    LinkedList<VenueBookingRecord> bookings;
    LinkedList<Tournament> tournaments;
    ScheduleIndex index;
    std::string error;
    std::string conflictId;

    bookings.push_back({
        "BK-1", "F1", "O1", "C1", "Khách", "0900000000",
        "2031-02-01", "08:00", "09:00", 60, 100000, "CONFIRMED"
    });
    assert(index.rebuild(bookings, tournaments, error));
    bookings.push_back({
        "BK-2", "F1", "O1", "C2", "Khách", "0900000001",
        "2031-02-01", "08:30", "09:30", 60, 100000, "CONFIRMED"
    });

    assert(!index.rebuild(bookings, tournaments, error));
    assert(!error.empty());
    assert(index.hasConflict("F1", "2031-02-01", 480, 540, conflictId));
    assert(conflictId == "BK-1");
}

void testRandomizedResultsMatchLinearScan() {
    std::cout << "  [RUN] testRandomizedResultsMatchLinearScan...\n";
    LinkedList<VenueBookingRecord> bookings;
    LinkedList<Tournament> tournaments;
    bool occupied[2][4][96] = {};
    unsigned int randomState = 0x5EED1234u;
    const int durations[] = {30, 60, 90};
    const char* fields[] = {"F1", "F2"};
    const char* days[] = {
        "2031-03-01", "2031-03-02", "2031-03-03", "2031-03-04"
    };

    for (int field = 0; field < 2; ++field) {
        for (int day = 0; day < 4; ++day) {
            for (int item = 0; item < 12; ++item) {
                const int startSlot = static_cast<int>(
                    nextRandom(randomState) % 90u);
                const int duration = durations[
                    nextRandom(randomState) % 3u];
                const int slotCount = duration / 15;
                bool free = startSlot + slotCount <= 96;
                for (int slot = startSlot;
                     free && slot < startSlot + slotCount; ++slot) {
                    free = !occupied[field][day][slot];
                }
                if (!free) continue;

                const bool cancelled =
                    nextRandom(randomState) % 5u == 0u;
                if (!cancelled) {
                    for (int slot = startSlot;
                         slot < startSlot + slotCount; ++slot) {
                        occupied[field][day][slot] = true;
                    }
                }
                const int start = startSlot * 15;
                const int end = start + duration;
                bookings.push_back({
                    "BK-R" + std::to_string(field) + "-" +
                        std::to_string(day) + "-" + std::to_string(item),
                    fields[field], "O1", "C1", "Khách", "0900000000",
                    days[day], formatTime(start), formatTime(end),
                    duration, 100000, cancelled ? "CANCELLED" : "CONFIRMED"
                });
            }
        }
    }

    for (int tournament = 0; tournament < 3; ++tournament) {
        const int field = static_cast<int>(nextRandom(randomState) % 2u);
        const int firstDay = static_cast<int>(nextRandom(randomState) % 2u);
        const int lastDay = firstDay + 1 +
            static_cast<int>(nextRandom(randomState) % 2u);
        bool placed = false;
        for (int attempt = 0; attempt < 96 && !placed; ++attempt) {
            const int startSlot = static_cast<int>(
                nextRandom(randomState) % 88u);
            const int duration = durations[
                nextRandom(randomState) % 3u];
            const int slotCount = duration / 15;
            bool free = startSlot + slotCount <= 96;
            for (int day = firstDay; free && day <= lastDay; ++day) {
                for (int slot = startSlot;
                     free && slot < startSlot + slotCount; ++slot) {
                    free = !occupied[field][day][slot];
                }
            }
            if (!free) continue;

            for (int day = firstDay; day <= lastDay; ++day) {
                for (int slot = startSlot;
                     slot < startSlot + slotCount; ++slot) {
                    occupied[field][day][slot] = true;
                }
            }
            const int start = startSlot * 15;
            const int end = start + duration;
            tournaments.push_back(Tournament(
                "GD-R" + std::to_string(tournament), "US01",
                "Giải ngẫu nhiên", fields[field], days[firstDay],
                days[lastDay], "", TournamentStatus::IN_PROGRESS, "",
                "Chủ giải", formatTime(start) + " - " + formatTime(end)
            ));
            placed = true;
        }
    }

    ScheduleIndex index;
    std::string error;
    assert(index.rebuild(bookings, tournaments, error));
    for (int field = 0; field < 2; ++field) {
        for (int day = 0; day < 4; ++day) {
            for (int start = 0; start <= 1440; start += 15) {
                for (int duration : durations) {
                    std::string linearId;
                    std::string indexedId;
                    const bool linear = linearConflict(
                        bookings, tournaments, fields[field], days[day],
                        start, start + duration, linearId);
                    const bool indexed = index.hasConflict(
                        fields[field], days[day], start, start + duration,
                        indexedId);
                    assert(indexed == linear);
                    if (indexed) assert(!indexedId.empty());
                }
            }
        }
    }
}

}  // namespace

int main() {
    std::cout << "=== CORE UNIT TEST: ScheduleIndex ===\n";
    testEmptyAndTouchingEdges();
    testCancelledBookingCanBeRebooked();
    testMultiDayTournamentStatuses();
    testRejectsOverlappingLoadedIntervals();
    testRandomizedResultsMatchLinearScan();
    std::cout << ">>> SCHEDULE INDEX TESTS COMPLETED <<<\n\n";
    return 0;
}
