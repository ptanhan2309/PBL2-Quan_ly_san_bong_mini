#pragma once

#include <string>
#include "Core/LinkedList.h"
#include "Core/Queue.h"
#include "Tournament/Tournament.h"
#include "Tournament/TournamentMatch.h"

class TournamentRepository;
class VenueRepository;

// LÝ DO CHỌN: TournamentService tập trung vòng đời yêu cầu giải, quyết định của chủ sân,
// kiểm tra trùng lịch và tạo hàng đợi lịch trận cho giải đã được duyệt.
class TournamentService {
private:
    TournamentRepository& tournament_repository_;
    const VenueRepository& venue_repository_;

    bool validateSchedule(const Tournament& tournament, std::string& error) const;

public:
    TournamentService(TournamentRepository& tournamentRepository,
                      const VenueRepository& venueRepository);

    bool requestTournament(const Tournament& tournament, std::string& error);
    bool confirmTournament(Tournament& tournament, const std::string& bookingId, std::string& error);
    Queue<TournamentMatch> buildMatchScheduleQueue(const std::string& tournamentId,
                                                   const std::string& date,
                                                   const std::string& firstStart,
                                                   int teamCount) const;

    bool loadAllTournaments(LinkedList<Tournament>& tournaments, std::string& error) const;
    bool getTournamentById(const std::string& tournamentId, Tournament& out, std::string& error) const;
    bool duyetGiaiDau(const std::string& tournamentId, std::string& error);
    bool tuChoiGiaiDau(const std::string& tournamentId, const std::string& reason, std::string& error);
    bool taoGiaiDauThuCong(const Tournament& tournament, std::string& outId, std::string& error);
    bool suaGiaiDau(const Tournament& tournament, std::string& error);
    bool huyGiaiDau(const std::string& tournamentId, std::string& error);
    bool guiYeuCauTaoGiai(const Tournament& tournament, std::string& outId, std::string& error);
    bool checkOverlap(const Tournament& tournament, const std::string& excludeId, std::string& error) const;

};