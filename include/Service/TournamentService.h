#pragma once

#include <string>
#include "Core/LinkedList.h"
#include "Core/Queue.h"
#include "Tournament/Tournament.h"

class TournamentRepository;
class VenueRepository;

// LÝ DO CHỌN: TournamentService tập trung vòng đời yêu cầu giải, quyết định của chủ sân,
// kiểm tra trùng lịch và xếp các yêu cầu chờ duyệt theo thứ tự gửi.
class TournamentService {
private:
    TournamentRepository& tournament_repository_;
    const VenueRepository& venue_repository_;

    bool validateSchedule(const Tournament& tournament, std::string& error) const;
    bool confirmTournament(Tournament& tournament, const std::string& bookingId, std::string& error);

public:
    TournamentService(TournamentRepository& tournamentRepository,
                      const VenueRepository& venueRepository);

    // LÝ DO CHỌN Queue: yêu cầu gửi trước được hiển thị trước (FIFO).
    static Queue<std::string> taoHangDoiChoDuyet(const LinkedList<Tournament>& tournaments);

    bool loadAllTournaments(LinkedList<Tournament>& tournaments, std::string& error) const;
    bool getTournamentById(const std::string& tournamentId, Tournament& out, std::string& error) const;
    bool duyetGiaiDau(const std::string& tournamentId, std::string& error, long long priceVnd = 0);
    bool withdraw(const std::string& id, const std::string& customer, std::string& error);
    bool tuChoiGiaiDau(const std::string& tournamentId, const std::string& reason, std::string& error);
    bool taoGiaiDauThuCong(const Tournament& tournament, std::string& outId, std::string& error);
    bool suaGiaiDau(const Tournament& tournament, std::string& error);
    bool huyGiaiDau(const std::string& tournamentId, std::string& error);
    bool guiYeuCauTaoGiai(const Tournament& tournament, std::string& outId, std::string& error);
    bool checkOverlap(const Tournament& tournament, const std::string& excludeId, std::string& error) const;

};