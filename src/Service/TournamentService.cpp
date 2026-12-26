#include "Service/TournamentService.h"

#include <cstdio>
#include <string>

#include "Core/DateTime.h"
#include "Repository/VenueRepository.h"
#include "Repository/TournamentRepository.h"
#include "Service/AvailabilityService.h"

namespace {

// LÝ DO CHỌN: Sinh mã theo max sequence để không bao giờ bị trùng lặp ID khi có bản ghi bị xóa.
int timMaxSeq(const LinkedList<std::string>& ids, const std::string& prefix) {
    int maxSeq = 0;
    for (auto* n = ids.get_head(); n != nullptr; n = n->next) {
        const std::string& id = n->data;
        if (id.rfind(prefix, 0) == 0 && id.length() > prefix.length()) {
            try {
                int seq = std::stoi(id.substr(prefix.length()));
                if (seq > maxSeq) maxSeq = seq;
            } catch (...) {}
        }
    }
    return maxSeq;
}

}  // namespace

TournamentService::TournamentService(TournamentRepository& tournamentRepository,
                                     const VenueRepository& venueRepository)
    : tournament_repository_(tournamentRepository),
      venue_repository_(venueRepository) {}

bool TournamentService::requestTournament(const Tournament& tournament,
                                          std::string& error) {
    if (!tournament.isPending()) {
        error = u8"Yêu cầu mới phải ở trạng thái chờ duyệt.";
        return false;
    }
    return validateSchedule(tournament, error) && tournament_repository_.save(tournament, error);
}

bool TournamentService::confirmTournament(Tournament& tournament,
                                          const std::string& bookingId,
                                          std::string& error) {
    Tournament current;
    if (!tournament_repository_.findById(tournament.getTournamentId(), current, error)) return false;
    if (!current.isPending()) {
        error = u8"Chỉ có thể duyệt yêu cầu đang chờ duyệt.";
        return false;
    }
    if (!validateSchedule(current, error) ||
        !checkOverlap(current, current.getTournamentId(), error)) return false;
    current.confirm(bookingId);
    if (!tournament_repository_.update(current, error)) return false;
    tournament = current;
    return true;
}

Queue<TournamentMatch> TournamentService::buildMatchScheduleQueue(
    const std::string& tournamentId,
    const std::string& date,
    const std::string& firstStart,
    int teamCount
) const {
    Queue<TournamentMatch> queue;
    if (teamCount < 2) return queue;
    int hour = 8, minute = 0;
    if (firstStart.length() == 5 && firstStart[2] == ':') {
        try {
            hour = std::stoi(firstStart.substr(0, 2));
            minute = std::stoi(firstStart.substr(3, 2));
        } catch (...) {}
    }
    int matchIndex = 1;
    for (int i = 1; i <= teamCount; i += 2) {
        if (i + 1 > teamCount) break;
        char homeId[32], awayId[32], matchId[32], timeBuf[16];
        std::snprintf(homeId, sizeof(homeId), "TM-%02d", i);
        std::snprintf(awayId, sizeof(awayId), "TM-%02d", i + 1);
        std::snprintf(matchId, sizeof(matchId), "MTH-%s-%02d",
                      tournamentId.c_str(), matchIndex);
        std::snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", hour, minute);
        queue.enqueue(TournamentMatch(
            matchId, tournamentId, homeId, awayId, 1, date, timeBuf, 0, 0, false
        ));
        minute += 90;
        hour += minute / 60;
        minute %= 60;
        ++matchIndex;
    }
    return queue;
}

bool TournamentService::loadAllTournaments(LinkedList<Tournament>& tournaments,
                                          std::string& error) const {
    return tournament_repository_.loadAll(tournaments, error);
}

bool TournamentService::getTournamentById(const std::string& tournamentId,
                                         Tournament& out,
                                         std::string& error) const {
    return tournament_repository_.findById(tournamentId, out, error);
}

bool TournamentService::validateSchedule(const Tournament& tournament,
                                         std::string& error) const {
    if (tournament.getName().find_first_not_of(" \t\r\n") == std::string::npos) {
        error = u8"Tên giải đấu không được để trống.";
        return false;
    }

    const std::string first = DateTime::toIsoDate(tournament.getStartDate());
    const std::string last = DateTime::toIsoDate(tournament.getEndDate());
    int start = 0, end = 0;
    if (first.empty() || last.empty() || last < first) {
        error = u8"Ngày giải đấu không hợp lệ. Ngày kết thúc phải từ ngày bắt đầu trở đi.";
        return false;
    }
    if (!AvailabilityService::parseInterval(tournament.getTimeSlot(), start, end)) {
        error = u8"Khung giờ thi đấu không hợp lệ.";
        return false;
    }
    if (DateTime::isPastSlot(first, DateTime::formatMinutes(start))) {
        error = u8"Giờ bắt đầu giải đấu đã qua.";
        return false;
    }

    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenueFacilityRecord> facilities;
    if (!venue_repository_.loadFields(fields, error) ||
        !venue_repository_.loadFacilities(facilities, error)) return false;
    const auto* field = fields.findIf([&tournament](const VenueFieldRecord& field) {
        return field.fieldId == tournament.getRequestedFieldId();
    });
    if (!field || field->status != 0) {
        error = u8"Sân " + tournament.getRequestedFieldId() + u8" không nhận đặt chỗ hoặc đang bảo trì.";
        return false;
    }
    const auto* facility = facilities.findIf([field](const VenueFacilityRecord& facility) {
        return facility.ownerId == field->ownerId;
    });
    if (!facility) {
        error = u8"Không tìm thấy cơ sở của sân " + field->fieldId + ".";
        return false;
    }
    const int opening = AvailabilityService::minutes(facility->openTime);
    const int closing = AvailabilityService::minutes(facility->closeTime);
    if (opening < 0 || closing <= opening || start < opening || end > closing) {
        error = u8"Khung giờ giải đấu nằm ngoài giờ hoạt động của sân " + field->fieldId +
                " (" + facility->openTime + " - " + facility->closeTime + ").";
        return false;
    }
    return true;
}

bool TournamentService::checkOverlap(const Tournament& tournament,
                                    const std::string& excludeId,
                                    std::string& error) const {
    const std::string startDateIso = DateTime::toIsoDate(tournament.getStartDate());
    const std::string endDateIso   = DateTime::toIsoDate(tournament.getEndDate());

    if (!DateTime::isValidDate(startDateIso) || !DateTime::isValidDate(endDateIso)) {
        error = u8"Định dạng ngày giải đấu không hợp lệ (cần dd/MM/yyyy).";
        return false;
    }
    if (DateTime::compareDate(endDateIso, startDateIso) < 0) {
        error = u8"Ngày kết thúc giải đấu phải sau hoặc cùng ngày bắt đầu.";
        return false;
    }

    int start = 0, end = 0;
    if (!AvailabilityService::parseInterval(tournament.getTimeSlot(), start, end)) {
        error = u8"Khung giờ thi đấu không hợp lệ.";
        return false;
    }

    // 1. Kiểm tra trùng lịch với giải đấu khác
    LinkedList<Tournament> allTournaments;
    if (!tournament_repository_.loadAll(allTournaments, error)) return false;
    {
        for (auto* node = allTournaments.get_head(); node != nullptr; node = node->next) {
            const Tournament& existing = node->data;
            if (existing.getTournamentId() == excludeId) continue;
            if (!AvailabilityService::reservesTime(existing.getStatus())) continue;
            if (existing.getRequestedFieldId() != tournament.getRequestedFieldId()) continue;

            const std::string exStartIso = DateTime::toIsoDate(existing.getStartDate());
            const std::string exEndIso   = DateTime::toIsoDate(existing.getEndDate());
            if (exStartIso.empty() || exEndIso.empty() || exStartIso > exEndIso) { error = "Invalid stored tournament dates"; return false; }

            bool dateOverlap = (DateTime::compareDate(startDateIso, exEndIso) <= 0 &&
                                DateTime::compareDate(endDateIso, exStartIso) >= 0);
            if (dateOverlap) {
                int existingStart = 0, existingEnd = 0;
                if (!AvailabilityService::parseInterval(existing.getTimeSlot(), existingStart, existingEnd)) {
                    error = u8"Khung giờ của giải " + existing.getTournamentId() + u8" không hợp lệ.";
                    return false;
                }
                if (AvailabilityService::overlap(start, end, existingStart, existingEnd)) {
                    error = u8"Lỗi nghiệp vụ: Trùng lịch sân với giải đấu " +
                            existing.getName() + " (" + existing.getStartDate() +
                            " - " + existing.getEndDate() + ")!";
                    return false;
                }
            }
        }
    }

    // 2. Kiểm tra trùng lịch với đơn đặt sân còn hiệu lực
    LinkedList<VenueBookingRecord> bookings;
    if (!venue_repository_.loadBookings(bookings, error)) return false;
    {
        for (auto* node = bookings.get_head(); node != nullptr; node = node->next) {
            const VenueBookingRecord& b = node->data;
            if (b.fieldId != tournament.getRequestedFieldId()) continue;
            if (Booking::textToStatus(b.status) == BookingStatus::CANCELLED) continue;

            const std::string bDateIso = DateTime::toIsoDate(b.date);
            if (bDateIso.empty()) {
                error = u8"Ngày của đơn " + b.bookingId + u8" không hợp lệ.";
                return false;
            }
            if (bDateIso >= startDateIso && bDateIso <= endDateIso) {
                const int bookingStart = AvailabilityService::minutes(b.startTime);
                const int bookingEnd = AvailabilityService::minutes(b.endTime);
                if (bookingStart < 0 || bookingEnd <= bookingStart) {
                    error = u8"Khung giờ của đơn " + b.bookingId + u8" không hợp lệ.";
                    return false;
                }
                if (AvailabilityService::overlap(start, end, bookingStart, bookingEnd)) {
                    error = u8"Lỗi nghiệp vụ: Trùng lịch sân " + tournament.getRequestedFieldId() +
                            u8" với đơn đặt sân " + b.bookingId + u8" (" + b.date + " " +
                            b.startTime + "-" + b.endTime + ")!";
                    return false;
                }
            }
        }
    }

    return true;
}

bool TournamentService::duyetGiaiDau(const std::string& tournamentId,
                                    std::string& error) {
    Tournament target(tournamentId);
    return confirmTournament(target, "", error);
}

bool TournamentService::tuChoiGiaiDau(const std::string& tournamentId,
                                     const std::string& reason,
                                     std::string& error) {
    Tournament target;
    if (!tournament_repository_.findById(tournamentId, target, error)) {
        return false;
    }
    if (!target.isPending()) { error = "Only pending tournaments may be rejected"; return false; }
    target.reject(reason.empty() ? u8"Trùng lịch sân hoặc quy mô không phù hợp." : reason);
    return tournament_repository_.update(target, error);
}

bool TournamentService::taoGiaiDauThuCong(const Tournament& tournament,
                                         std::string& outId,
                                         std::string& error) {
    outId.clear();
    if (!validateSchedule(tournament, error) || !checkOverlap(tournament, "", error)) return false;

    Tournament g = tournament;
    if (g.getTournamentId().empty()) {
        LinkedList<Tournament> list;
        if (!tournament_repository_.loadAll(list, error)) return false;
        LinkedList<std::string> ids;
        for (auto* n = list.get_head(); n != nullptr; n = n->next) ids.push_back(n->data.getTournamentId());
        int nextSeq = timMaxSeq(ids, "GD-") + 1;
        char buf[32];
        std::snprintf(buf, sizeof(buf), "GD-%02d", nextSeq);
        g.setTournamentId(buf);
    }
    g = Tournament(g.getTournamentId(), g.getRequesterUserId(), g.getName(), g.getRequestedFieldId(), g.getStartDate(), g.getEndDate(), g.getNote(), TournamentStatus::CONFIRMED, g.getConfirmedBookingId(), g.getRequesterName(), g.getTimeSlot(), g.getRejectReason());
    if (!tournament_repository_.save(g, error)) return false;
    outId = g.getTournamentId();
    return true;
}

bool TournamentService::suaGiaiDau(const Tournament& tournament,
                                  std::string& error) {
    Tournament target;
    if (!tournament_repository_.findById(tournament.getTournamentId(), target, error)) {
        return false;
    }
    if (target.isFinished() || target.isRejected() || target.getStatus() != tournament.getStatus()) {
        error = "Invalid tournament modification"; return false;
    }
    const bool scheduleChanged = target.getRequestedFieldId() != tournament.getRequestedFieldId() ||
        DateTime::toIsoDate(target.getStartDate()) != DateTime::toIsoDate(tournament.getStartDate()) ||
        DateTime::toIsoDate(target.getEndDate()) != DateTime::toIsoDate(tournament.getEndDate()) ||
        target.getTimeSlot() != tournament.getTimeSlot();
    if (tournament.getName().find_first_not_of(" \t\r\n") == std::string::npos) {
        error = u8"Tên giải đấu không được để trống.";
        return false;
    }
    if (scheduleChanged && !validateSchedule(tournament, error)) return false;
    if (scheduleChanged && target.isApproved() &&
        !checkOverlap(tournament, tournament.getTournamentId(), error)) return false;
    return tournament_repository_.update(tournament, error);
}

bool TournamentService::huyGiaiDau(const std::string& tournamentId,
                                  std::string& error) {
    Tournament target;
    if (!tournament_repository_.findById(tournamentId, target, error)) return false;
    if (target.isFinished() || target.isRejected()) { error = "Tournament is already closed"; return false; }
    target.cancel();
    return tournament_repository_.update(target, error);
}

bool TournamentService::guiYeuCauTaoGiai(const Tournament& tournament,
                                        std::string& outId,
                                        std::string& error) {
    outId.clear();
    if (!validateSchedule(tournament, error)) return false;

    Tournament g = tournament;
    if (g.getTournamentId().empty()) {
        LinkedList<Tournament> list;
        if (!tournament_repository_.loadAll(list, error)) return false;
        LinkedList<std::string> ids;
        for (auto* n = list.get_head(); n != nullptr; n = n->next) ids.push_back(n->data.getTournamentId());
        int nextSeq = timMaxSeq(ids, "GD-") + 1;
        char buf[32];
        std::snprintf(buf, sizeof(buf), "GD-%02d", nextSeq);
        g.setTournamentId(buf);
    }
    g = Tournament(g.getTournamentId(), g.getRequesterUserId(), g.getName(), g.getRequestedFieldId(), g.getStartDate(), g.getEndDate(), g.getNote(), TournamentStatus::REQUESTED, g.getConfirmedBookingId(), g.getRequesterName(), g.getTimeSlot(), g.getRejectReason());
    if (!tournament_repository_.save(g, error)) return false;
    outId = g.getTournamentId();
    return true;
}

