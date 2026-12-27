#pragma once

#include <string>

#include "Core/AVLTree.h"
#include "Core/LinkedList.h"
#include "Repository/VenueRepository.h"

struct SlotSuggestion {
    std::string fieldId;
    std::string fieldName;
    std::string startTime;
    std::string endTime;
    long long priceVnd = 0;
    int startMinutes = 0;
    int offsetMinutes = 0;       // độ lệch so với giờ khách muốn
    bool preferredField = false; // đúng sân khách đã chọn
};

struct SuggestionRequest {
    std::string facilityId;
    std::string preferredFieldId;
    int fieldSize = 5;
    std::string date;
    std::string startTime;
    int durationMinutes = 60;
};

class SuggestionService {
public:
    static constexpr int MAX_RESULTS = 3;
    static constexpr int MAX_OFFSET = 120; // phút
    static constexpr int STEP = 30;        // cùng bước giờ với getSlots

    // Mỗi giờ bắt đầu chỉ giữ một phương án, để 3 gợi ý không trùng giờ.
    using Candidates = AVLTree<int, SlotSuggestion>;

    explicit SuggestionService(const VenueRepository& repository);

    bool suggest(const SuggestionRequest& request,
                 LinkedList<SlotSuggestion>& out,
                 std::string& error) const;

    // Hai hàm thuần (không đọc file) để test được trực tiếp.
    // busy phải theo thứ tự giờ bắt đầu và không chồng lấn. O(n + S log S).
    static void collectFromField(const SuggestionRequest& request,
                                 const VenueFacilityRecord& facility,
                                 const VenueFieldRecord& field,
                                 const LinkedList<VenuePriceRecord>& prices,
                                 const LinkedList<ScheduleIndex::Busy>& busy,
                                 Candidates& candidates);
    static void pickBest(const Candidates& candidates,
                         LinkedList<SlotSuggestion>& out);

private:
    const VenueRepository& repository_;
};
