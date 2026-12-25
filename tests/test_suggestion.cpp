#include <cassert>
#include <iostream>
#include <string>

#include "Core/TopK.h"
#include "Service/SuggestionService.h"

struct Smaller {
    bool operator()(int a, int b) const { return a < b; }
};

static LinkedList<VenuePriceRecord> makePrices() {
    LinkedList<VenuePriceRecord> prices;
    for (int m = 17 * 60; m <= 21 * 60; m += 30) {
        const std::string start = std::to_string(m / 60) + (m % 60 ? ":30" : ":00");
        prices.push_back({"O1", 7, 90, start, 300000});
    }
    return prices;
}

int main() {
    TopK<int, 3, Smaller> heap;
    for (int v : {9, 4, 7, 1, 8, 2}) heap.push(v);
    int best[3];
    assert(heap.extractSorted(best) == 3);
    assert(best[0] == 1 && best[1] == 2 && best[2] == 4);

    SuggestionRequest request{"O1", "A", 7, "2099-01-10", "18:00", 90};
    const VenueFacilityRecord facility{"O1", "CS", "", "", "17:00", "22:00", true, true};
    const VenueFieldRecord a{"A", "O1", "San A", 7, 0, ""};
    const VenueFieldRecord b{"B", "O1", "San B", 7, 0, ""};
    const auto prices = makePrices();

    // Sân A bận 17:30-19:30, sân B bận 18:00-19:00.
    LinkedList<ScheduleIndex::Busy> busyA, busyB;
    busyA.push_back({17 * 60 + 30, 19 * 60 + 30});
    busyB.push_back({18 * 60, 19 * 60});

    SuggestionService::Candidates candidates;
    SuggestionService::collectFromField(request, facility, a, prices, busyA, candidates);
    SuggestionService::collectFromField(request, facility, b, prices, busyB, candidates);
    LinkedList<SlotSuggestion> out;
    SuggestionService::pickBest(candidates, out);

    assert(out.size() == 3);
    auto* n = out.get_head();
    assert(n->data.fieldId == "B" && n->data.startTime == "19:00");  // lệch 60
    n = n->next;
    assert(n->data.fieldId == "A" && n->data.startTime == "19:30");  // đúng sân được ưu tiên
    n = n->next;
    assert(n->data.startTime == "20:00" && n->data.fieldId == "A");  // lệch 120

    // Kín cả buổi thì không có gợi ý.
    LinkedList<ScheduleIndex::Busy> full;
    full.push_back({17 * 60, 22 * 60});
    SuggestionService::Candidates none;
    SuggestionService::collectFromField(request, facility, a, prices, full, none);
    SuggestionService::pickBest(none, out);
    assert(out.size() == 0);

    // Chạm mép giờ không tính là trùng.
    LinkedList<ScheduleIndex::Busy> edge;
    edge.push_back({19 * 60 + 30, 22 * 60});
    SuggestionService::Candidates touching;
    SuggestionService::collectFromField(request, facility, a, prices, edge, touching);
    SuggestionService::pickBest(touching, out);
    assert(out.get_head()->data.startTime == "18:00");
    assert(out.get_head()->data.endTime == "19:30");

    std::cout << ">>> SUGGESTION TESTS PASSED! <<<" << std::endl;
    return 0;
}
