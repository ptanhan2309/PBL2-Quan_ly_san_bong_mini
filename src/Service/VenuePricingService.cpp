#include "Service/VenuePricingService.h"

#include "Service/AvailabilityService.h"
#include "Service/VenueRules.h"

VenuePricingService::VenuePricingService(const VenueRepository& repository)
    : repository_(repository) {}

bool VenuePricingService::getMatrixPrice(
    const std::string& facilityId,
    int fieldSize,
    int durationMinutes,
    const std::string& startTime,
    long long& outPrice,
    std::string& error
) const {
    outPrice = 0;
    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadPrices(prices, error)) return false;
    return VenueRules::findPrice(
        prices, facilityId, fieldSize, durationMinutes, startTime, outPrice
    );
}

bool VenuePricingService::getPriceMatrix(
    LinkedList<VenuePriceRecord>& prices,
    std::string& error
) const {
    return repository_.loadPrices(prices, error);
}

namespace {
bool validSlot(const VenueFacilityRecord& f, int duration, const std::string& startTime) {
    const int start = AvailabilityService::minutes(startTime);
    const int open = AvailabilityService::minutes(f.openTime);
    const int close = AvailabilityService::minutes(f.closeTime);
    return VenueRules::isValidDuration(duration) &&
        (duration == 60 ? f.allows60Minutes : f.allows90Minutes) &&
        open >= 0 && start >= open && start + duration <= close && (start - open) % 30 == 0;
}
}

bool VenuePricingService::getLowestPrice(const std::string& facilityId, long long& priceVnd,
                                        std::string& error) const {
    priceVnd = 0;
    LinkedList<VenuePriceRecord> prices;
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenueFacilityRecord> facilities;
    if (!repository_.loadPrices(prices, error) || !repository_.loadFields(fields, error) ||
        !repository_.loadFacilities(facilities, error)) return false;
    const auto* f = facilities.findIf([&](const auto& x){return x.facilityKey() == facilityId;});
    if (!f || !f->active) return true;
    for (auto* n = prices.get_head(); n; n = n->next) {
        const auto& p = n->data;
        if (p.facilityKey() != facilityId || p.priceVnd <= 0 ||
            !validSlot(*f, p.durationMinutes, p.startTime)) continue;
        if (!fields.findIf([&](const auto& x){return x.facilityKey() == facilityId &&
                    x.status == 0 && x.size == p.fieldSize;})) continue;
        if (!priceVnd || p.priceVnd < priceVnd) priceVnd = p.priceVnd;
    }
    return true;
}

bool VenuePricingService::setPrices(const std::string& owner, const std::string& facility,
                                    const LinkedList<VenuePriceRecord>& changes, std::string& error) const {
    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadFacilities(facilities, error) || !repository_.loadPrices(prices, error)) return false;
    const auto* f = facilities.findIf([&](const auto& x){return x.ownerId == owner && x.facilityKey() == facility;});
    if (!f) {error = "Không có quyền sửa bảng giá cơ sở."; return false;}
    if (changes.isEmpty()) {error = "Chưa chọn thay đổi bảng giá."; return false;}
    // LÝ DO CHỌN: xác thực tất cả ô trước khi ghi một snapshot duy nhất.
    for (auto* n = changes.get_head(); n; n = n->next) {
        const auto& p = n->data;
        if (!VenueRules::isValidFieldSize(p.fieldSize) || p.priceVnd <= 0 || p.priceVnd > 100000000 ||
            !validSlot(*f, p.durationMinutes, p.startTime)) {
            error = "Giá, thời lượng hoặc khung giờ không hợp lệ."; return false;
        }
        auto* old = prices.findIf([&](const auto& x){return x.facilityKey() == facility &&
            x.fieldSize == p.fieldSize && x.durationMinutes == p.durationMinutes && x.startTime == p.startTime;});
        if (old) old->priceVnd = p.priceVnd;
        else prices.push_back({owner,p.fieldSize,p.durationMinutes,p.startTime,p.priceVnd,facility});
    }
    return repository_.savePrices(prices,error);
}
bool VenuePricingService::setFieldPrice(const std::string& owner, int fieldSize, int duration,
                                        const std::string& start, long long price, std::string& error,
                                        bool allStarts, const std::string& facilityId) const {
    const std::string target = facilityId.empty() ? owner : facilityId;
    LinkedList<VenuePriceRecord> changes;
    if (!allStarts) changes.push_back({owner,fieldSize,duration,start,price,target});
    else {
        LinkedList<VenueFacilityRecord> facilities;
        if (!repository_.loadFacilities(facilities,error)) return false;
        const auto* f = facilities.findIf([&](const auto& x){return x.ownerId == owner && x.facilityKey() == target;});
        if (!f) {error = "Không có quyền sửa bảng giá."; return false;}
        LinkedList<VenuePriceRecord> prices;
        if (!repository_.loadPrices(prices,error)) return false;
        for (auto* n=prices.get_head();n;n=n->next) {
            auto p=n->data;
            if (p.facilityKey()==target && p.fieldSize==fieldSize && p.durationMinutes==duration &&
                validSlot(*f,duration,p.startTime)) {p.priceVnd=price;changes.push_back(p);}
        }
    }
    return setPrices(owner,target,changes,error);
}
