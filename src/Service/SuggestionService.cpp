#include "Service/SuggestionService.h"

#include "Core/DateTime.h"
#include "Core/TopK.h"
#include "Service/AvailabilityService.h"
#include "Service/VenueRules.h"

namespace {

// Thứ tự ưu tiên: lệch ít, đúng sân, giá thấp, giờ sớm.
struct BetterSuggestion {
    bool operator()(const SlotSuggestion& a, const SlotSuggestion& b) const {
        if (a.offsetMinutes != b.offsetMinutes) return a.offsetMinutes < b.offsetMinutes;
        if (a.preferredField != b.preferredField) return a.preferredField;
        if (a.priceVnd != b.priceVnd) return a.priceVnd < b.priceVnd;
        if (a.startMinutes != b.startMinutes) return a.startMinutes < b.startMinutes;
        return a.fieldId < b.fieldId;
    }
};

}  // namespace

SuggestionService::SuggestionService(const VenueRepository& repository)
    : repository_(repository) {}

void SuggestionService::collectFromField(
    const SuggestionRequest& request,
    const VenueFacilityRecord& facility,
    const VenueFieldRecord& field,
    const LinkedList<VenuePriceRecord>& prices,
    const LinkedList<ScheduleIndex::Busy>& busy,
    Candidates& candidates
) {
    const int wanted = AvailabilityService::minutes(request.startTime);
    const int opening = AvailabilityService::minutes(facility.openTime);
    const int closing = AvailabilityService::minutes(facility.closeTime);
    if (wanted < 0 || opening < 0 || closing <= opening) return;

    // Giờ thử và lịch bận cùng tăng dần, nên con trỏ chỉ đi tới một chiều.
    auto* next = busy.get_head();
    for (int start = opening; start + request.durationMinutes <= closing; start += STEP) {
        const int end = start + request.durationMinutes;
        while (next != nullptr && next->data.end <= start) next = next->next;
        if (next != nullptr && next->data.start < end) continue;

        const int offset = start > wanted ? start - wanted : wanted - start;
        if (offset > MAX_OFFSET) continue;

        SlotSuggestion item;
        item.startTime = DateTime::formatMinutes(start);
        if (DateTime::isPastSlot(request.date, item.startTime)) continue;
        if (!VenueRules::findPrice(prices, field.facilityKey(), field.size,
                                   request.durationMinutes, item.startTime,
                                   item.priceVnd)) {
            continue;
        }
        item.fieldId = field.fieldId;
        item.fieldName = field.name;
        item.endTime = DateTime::formatMinutes(end);
        item.startMinutes = start;
        item.offsetMinutes = offset;
        item.preferredField = field.fieldId == request.preferredFieldId;

        SlotSuggestion* current = candidates.find(start);
        if (current == nullptr) {
            candidates.insert(start, item);
        } else if (BetterSuggestion()(item, *current)) {
            *current = item;
        }
    }
}

void SuggestionService::pickBest(const Candidates& candidates,
                                 LinkedList<SlotSuggestion>& out) {
    out.clear();
    TopK<SlotSuggestion, MAX_RESULTS, BetterSuggestion> heap;
    candidates.forEachInOrder(
        [&heap](const Candidates::Entry& entry) { heap.push(entry.value); });
    SlotSuggestion best[MAX_RESULTS];
    const int count = heap.extractSorted(best);
    for (int i = 0; i < count; ++i) out.push_back(best[i]);
}

bool SuggestionService::suggest(const SuggestionRequest& request,
                                LinkedList<SlotSuggestion>& out,
                                std::string& error) const {
    error.clear();
    out.clear();
    const std::string date = DateTime::toIsoDate(request.date);
    if (date.empty() || DateTime::isPastDate(date) ||
        !VenueRules::isValidDuration(request.durationMinutes) ||
        !VenueRules::isValidFieldSize(request.fieldSize) ||
        AvailabilityService::minutes(request.startTime) < 0) {
        error = "Ngày, giờ, loại sân hoặc thời lượng không hợp lệ.";
        return false;
    }

    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadFacilities(facilities, error) ||
        !repository_.loadFields(fields, error) ||
        !repository_.loadPrices(prices, error)) {
        return false;
    }
    const VenueFacilityRecord* facility = nullptr;
    for (auto* n = facilities.get_head(); n != nullptr; n = n->next) {
        if (n->data.facilityKey() == request.facilityId) facility = &n->data;
    }
    if (facility == nullptr || !facility->active) {
        error = "Không tìm thấy thông tin cơ sở của sân.";
        return false;
    }
    if ((request.durationMinutes == 60 && !facility->allows60Minutes) ||
        (request.durationMinutes == 90 && !facility->allows90Minutes)) {
        error = "Cơ sở không hỗ trợ thời lượng ca đã chọn.";
        return false;
    }

    Candidates candidates;
    for (auto* n = fields.get_head(); n != nullptr; n = n->next) {
        const VenueFieldRecord& field = n->data;
        if (field.facilityKey() != request.facilityId || field.ownerId != facility->ownerId || field.size != request.fieldSize ||
            field.status != 0) {
            continue;
        }
        LinkedList<ScheduleIndex::Busy> busy;
        if (!repository_.getBusyIntervals(field.fieldId, date, busy, error)) return false;
        collectFromField(request, *facility, field, prices, busy, candidates);
    }
    pickBest(candidates, out);
    return true;
}
