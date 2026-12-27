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

bool VenuePricingService::getLowestPrice(
    const std::string& facilityId,
    long long& priceVnd,
    std::string& error
) const {
    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadPrices(prices, error)) return false;
    priceVnd = 0;
    for (auto* node = prices.get_head(); node != nullptr; node = node->next) {
        const VenuePriceRecord& price = node->data;
        if (price.facilityKey() == facilityId &&
            (priceVnd == 0 || price.priceVnd < priceVnd)) {
            priceVnd = price.priceVnd;
        }
    }
    return true;
}

bool VenuePricingService::setFieldPrice(
    const std::string& requesterOwnerId,
    int fieldSize,
    int durationMinutes,
    const std::string& startTime,
    long long priceVnd,
    std::string& error,
    bool allStarts, const std::string& facilityId
) const {
    error.clear();
    if (!VenueRules::isValidFieldSize(fieldSize) ||
        !VenueRules::isValidDuration(durationMinutes) ||
        (!allStarts && AvailabilityService::minutes(startTime) < 0) ||
        priceVnd <= 0) {
        error = "Loại sân, ca, thời lượng hoặc giá không hợp lệ.";
        return false;
    }
    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadFacilities(facilities, error) ||
        !repository_.loadPrices(prices, error)) {
        return false;
    }
    const std::string target = facilityId.empty() ? requesterOwnerId : facilityId;
    bool ownerExists = false;
    for (auto* node = facilities.get_head(); node != nullptr; node = node->next) {
        ownerExists = ownerExists || (node->data.ownerId == requesterOwnerId && node->data.facilityKey() == target);
    }
    if (!ownerExists) {
        error = "Không có quyền sửa bảng giá của cơ sở này.";
        return false;
    }
    const auto matchesPrice = [&](const VenuePriceRecord& price) {
        return price.ownerId == requesterOwnerId && price.facilityKey() == target && price.fieldSize == fieldSize &&
               price.durationMinutes == durationMinutes &&
               (allStarts || price.startTime == startTime);
    };
    bool updated = false;
    if (!allStarts) {
        VenuePriceRecord* price = prices.findIf(matchesPrice);
        if (price != nullptr) {
            price->priceVnd = priceVnd;
            return repository_.savePrices(prices, error);
        }
    } else {
        prices.forEach([&](VenuePriceRecord& price) {
            if (matchesPrice(price)) {
                price.priceVnd = priceVnd;
                updated = true;
            }
        });
    }
    if (allStarts) {
        if (!updated) {
            error = "Cơ sở chưa có khung giờ thuộc loại sân và thời lượng này.";
            return false;
        }
    } else if (!updated) {
        prices.push_back({
            requesterOwnerId, fieldSize, durationMinutes, startTime, priceVnd, target
        });
    }
    return repository_.savePrices(prices, error);
}
