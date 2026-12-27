#pragma once

#include <string>

#include "Core/LinkedList.h"
#include "Repository/ScheduleIndex.h"
#include "Tournament/Tournament.h"
#include "Venue/VenueRecords.h"

class FileManager;

// LÝ DO CHỌN: Mỗi bản ghi có thể lưu trong LinkedList, còn các chỉ mục tra
// cứu được dựng lại từ dữ liệu bền vững để tránh lưu trùng trạng thái.
class VenueRepository {
private:
    FileManager& file_manager_;
    mutable ScheduleIndex schedule_index_;
    mutable bool schedule_index_ready_ = false;

    bool buildScheduleIndex(
        const LinkedList<VenueBookingRecord>& bookings,
        const LinkedList<Tournament>& tournaments,
        ScheduleIndex& staged,
        std::string& error
    ) const;
    bool ensureScheduleIndex(std::string& error) const;
    void installScheduleIndex(ScheduleIndex& staged) const noexcept;

    friend class TournamentRepository;

public:
    explicit VenueRepository(FileManager& fileManager);

    bool loadFacilities(LinkedList<VenueFacilityRecord>& records,
                        std::string& error) const;
    // LÝ DO CHỌN: nhật ký ghi nhiều file cho phép phục hồi khi ứng dụng tắt đột ngột.
    bool recoverFacilityCreation(std::string& error) const;
    bool commitFacilityCreation(const LinkedList<VenueFacilityRecord>& facilities,
                                const LinkedList<VenueFieldRecord>& fields,
                                const LinkedList<VenuePriceRecord>& prices, std::string& error) const;
    bool ensureFacilityCatalog(const LinkedList<VenueFacilityRecord>& records, std::string& error) const;
    bool saveFacilities(const LinkedList<VenueFacilityRecord>& records,
                        std::string& error) const;
    bool loadFields(LinkedList<VenueFieldRecord>& records,
                    std::string& error) const;
    bool hasFieldReview(const std::string& fieldId, bool& found, std::string& error) const;
    bool loadUsedFieldIds(LinkedList<std::string>& ids, std::string& error) const;
    bool saveFields(const LinkedList<VenueFieldRecord>& records,
                    std::string& error) const;
    bool loadPrices(LinkedList<VenuePriceRecord>& records,
                    std::string& error) const;
    bool savePrices(const LinkedList<VenuePriceRecord>& records,
                    std::string& error) const;
    bool updateFacilityHours(const std::string& ownerId,
                             const std::string& openTime,
                             const std::string& closeTime,
                             bool allows60Minutes,
                             bool allows90Minutes,
                             std::string& error) const;
    bool loadTournaments(LinkedList<Tournament>& records, std::string& error) const;
    bool loadBookings(LinkedList<VenueBookingRecord>& records,
                      std::string& error) const;
    bool saveBookings(const LinkedList<VenueBookingRecord>& records,
                      std::string& error) const;
    bool checkScheduleConflict(const std::string& fieldId,
                                const std::string& date,
                                int start,
                                int end,
                                bool& conflict,
                                std::string& conflictId,
                                std::string& error) const;
    bool getBusyIntervals(const std::string& fieldId,
                          const std::string& date,
                          LinkedList<ScheduleIndex::Busy>& out,
                          std::string& error) const;
    bool loadFieldImages(LinkedList<VenueFieldImageRecord>& records,
                         std::string& error) const;
    bool saveFieldImages(const LinkedList<VenueFieldImageRecord>& records,
                         std::string& error) const;
    bool migrateLegacyData(std::string& error) const;
    bool seedIfNeeded(std::string& error) const;
};
