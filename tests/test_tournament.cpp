#include <cassert>
#include <iostream>
#include <string>

#include "Core/DateTime.h"
#include "Core/Queue.h"
#include "Repository/TournamentRepository.h"
#include "Repository/VenueRepository.h"
#include "Service/TournamentService.h"
#include "Service/VenueService.h"
#include "Storage/FileManager.h"
#include "Tournament/Tournament.h"
#include "test_date_helpers.h"

int main() {
    FileManager fileManager;
    VenueRepository venueRepository(fileManager);
    TournamentRepository tournamentRepo(fileManager, venueRepository);
    TournamentService tournamentService(tournamentRepo, venueRepository);

    // 1. Test loadAllTournaments
    LinkedList<Tournament> list;
    std::string err;
    assert(tournamentService.loadAllTournaments(list, err));
    assert(list.size() > 0);

    // 2. Test buildMatchScheduleQueue (uses self-implemented Queue)
    Queue<TournamentMatch> schedule = tournamentService.buildMatchScheduleQueue(
        "GD-TEST", "2026-11-20", "18:00", 4
    );
    assert(schedule.size() == 2);
    assert(!schedule.isEmpty());
    assert(schedule.front().getHomeTeamId() == "TM-01");
    assert(schedule.front().getStartTime() == "18:00");
    assert(schedule.dequeue());
    assert(schedule.front().getHomeTeamId() == "TM-03");
    assert(schedule.front().getStartTime() == "19:30");
    assert(schedule.dequeue());
    assert(schedule.isEmpty());

    // 3. Test checkOverlap with existing tournament on field S7-01
    // GD-01 is 15/10/2026 - 20/10/2026, status = 2 (DangDienRa), slot: 17:30 - 21:00
    Tournament overlapTournament(
        "GD-99", "0999888777", "Giai Test Trung", "S7-01",
        "16/10/2026", "18/10/2026", "Test note",
        TournamentStatus::REQUESTED, "", "Test User", "18:00 - 20:00"
    );
    assert(!tournamentService.checkOverlap(overlapTournament, "GD-99", err));
    assert(!err.empty());

    // 4. Test non-overlapping tournament on a future date
    const std::string today = DateTime::today();
    Tournament validTournament(
        "GD-VALID", "0999888777", "Giai Hop Le", "S7-01",
        TestDates::toDayMonthYear(TestDates::addDays(today, 1)),
        TestDates::toDayMonthYear(TestDates::addDays(today, 4)), "Test note",
        TournamentStatus::REQUESTED, "", "Test User", "18:00 - 20:00"
    );
    assert(tournamentService.checkOverlap(validTournament, "GD-VALID", err));

    // Giữ sân cho cả khoảng ngày hoặc từ chối toàn bộ, kể cả khi xung đột ở ngày cuối.
    const auto firstDay = TestDates::addDays(today, 31);
    const auto lastDay = TestDates::addDays(today, 32);
    Tournament request(
        "GD-REGRESSION", "US02", "Giải kiểm thử lịch sân", "S5-04",
        firstDay, lastDay, "", TournamentStatus::REQUESTED, "", "Khách kiểm thử",
        "18:00 - 20:00"
    );
    std::string id;
    assert(tournamentService.guiYeuCauTaoGiai(request, id, err));
    bool busy = false;
    std::string conflictId;
    assert(venueRepository.checkScheduleConflict("S5-04", firstDay, 1080, 1140, busy, conflictId, err));
    assert(!busy);

    LinkedList<VenueFieldRecord> fields;
    assert(venueRepository.loadFields(fields, err));
    const auto originalFields = fields;
    auto* field = fields.findIf([](const auto& item) { return item.fieldId == "S5-04"; });
    assert(field);
    field->status = 2;
    assert(venueRepository.saveFields(fields, err));
    assert(!tournamentService.duyetGiaiDau(id, err));
    assert(err.find(u8"bảo trì") != std::string::npos);
    std::string manualId;
    assert(!tournamentService.taoGiaiDauThuCong(request, manualId, err));
    assert(manualId.empty());
    assert(venueRepository.saveFields(originalFields, err));

    LinkedList<VenueFacilityRecord> facilities;
    assert(venueRepository.loadFacilities(facilities, err));
    const auto* facility = facilities.findIf([field](const auto& item) { return item.ownerId == field->ownerId; });
    assert(facility);
    assert(venueRepository.updateFacilityHours(facility->ownerId, facility->openTime, "19:00",
        facility->allows60Minutes, facility->allows90Minutes, err));
    assert(!tournamentService.duyetGiaiDau(id, err));
    assert(err.find(u8"ngoài giờ") != std::string::npos);
    assert(venueRepository.updateFacilityHours(facility->ownerId, facility->openTime, facility->closeTime,
        facility->allows60Minutes, facility->allows90Minutes, err));

    LinkedList<VenueBookingRecord> bookings;
    assert(venueRepository.loadBookings(bookings, err));
    const auto originalBookings = bookings;
    bookings.push_back({"BK-TEST-LATE", "S5-04", facility->ownerId, "US02", "Khách kiểm thử",
                        "0909876543", lastDay, "19:00", "20:00", 60, 100000, "CONFIRMED"});
    assert(venueRepository.saveBookings(bookings, err));
    assert(!tournamentService.duyetGiaiDau(id, err));
    assert(err.find("BK-TEST-LATE") != std::string::npos);
    Tournament stored;
    assert(tournamentService.getTournamentById(id, stored, err) && stored.isPending());
    assert(venueRepository.checkScheduleConflict("S5-04", firstDay, 1080, 1140, busy, conflictId, err));
    assert(!busy);
    assert(venueRepository.saveBookings(originalBookings, err));

    assert(tournamentService.duyetGiaiDau(id, err));
    assert(venueRepository.checkScheduleConflict("S5-04", lastDay, 1080, 1140, busy, conflictId, err));
    assert(busy && conflictId == id);
    // Kiểm tra cả entry point đặt sân, không chỉ kiểm tra chỉ mục lịch.
    VenueService venueService(venueRepository);
    VenueBookingRequest bookingRequest;
    bookingRequest.customerId = "US02";
    bookingRequest.customerName = "Khách kiểm thử";
    bookingRequest.customerPhone = "0909876543";
    bookingRequest.fieldId = "S5-04";
    bookingRequest.date = lastDay;
    bookingRequest.startTime = "18:00";
    bookingRequest.durationMinutes = 60;
    std::string bookingId;
    assert(!venueService.createBooking(bookingRequest, bookingId, err));
    assert(bookingId.empty() && err.find(id) != std::string::npos);
    assert(tournamentService.getTournamentById(id, stored, err));
    stored.setTimeSlot("16:00 - 18:00");
    assert(tournamentService.suaGiaiDau(stored, err));
    assert(venueRepository.checkScheduleConflict("S5-04", firstDay, 1080, 1140, busy, conflictId, err));
    assert(!busy);
    assert(venueRepository.checkScheduleConflict("S5-04", lastDay, 960, 1020, busy, conflictId, err));
    assert(busy && conflictId == id);
    assert(tournamentService.huyGiaiDau(id, err));
    assert(venueRepository.checkScheduleConflict("S5-04", lastDay, 960, 1020, busy, conflictId, err));
    assert(!busy);
    bookingRequest.startTime = "16:00";
    assert(venueService.createBooking(bookingRequest, bookingId, err));
    assert(!bookingId.empty());
    assert(venueRepository.saveBookings(originalBookings, err));
    assert(tournamentRepo.remove(id, err));
    assert(tournamentService.taoGiaiDauThuCong(request, manualId, err));
    assert(venueRepository.checkScheduleConflict("S5-04", firstDay, 1080, 1140, busy, conflictId, err));
    assert(busy && conflictId == manualId);
    assert(tournamentRepo.remove(manualId, err));

    std::cout << "ALL TOURNAMENT REPOSITORY & SERVICE TESTS PASSED!" << std::endl;
    return 0;
}
