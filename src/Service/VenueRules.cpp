#include "Service/VenueRules.h"

bool VenueRules::isCancelled(const std::string& status) {
    return status == "CANCELLED" || status == u8"Đã hủy";
}

bool VenueRules::isValidFieldSize(int size) {
    return size == 5 || size == 7 || size == 11;
}

bool VenueRules::isValidDuration(int duration) {
    return duration == 60 || duration == 90;
}

bool VenueRules::findPrice(const LinkedList<VenuePriceRecord>& prices,
                           const std::string& facilityId,
                           int fieldSize,
                           int duration,
                           const std::string& startTime,
                           long long& amount) {
    for (auto* node = prices.get_head(); node != nullptr; node = node->next) {
        const VenuePriceRecord& price = node->data;
        if (price.facilityKey() == facilityId && price.fieldSize == fieldSize &&
            price.durationMinutes == duration && price.startTime == startTime) {
            amount = price.priceVnd;
            return true;
        }
    }
    return false;
}
