#include "Service/VenueService.h"
#include "Storage/BookingTransaction.h"

VenueService::VenueService(const VenueRepository& repository)
    : repository_(repository), pricing_service_(repository) {}

bool VenueService::initializeStorage(std::string& error) const {
    if (!BookingTransaction::recover(error)) return false;
    if (!repository_.recoverFacilityCreation(error)) return false;
    if (!repository_.migrateLegacyData(error)) return false;
    LinkedList<VenueFacilityRecord> facilities;
    LinkedList<VenueFieldRecord> fields;
    LinkedList<VenuePriceRecord> prices;
    if (!repository_.loadFacilities(facilities, error) ||
        !repository_.loadFields(fields, error) || !repository_.loadPrices(prices, error)) return false;
    const auto valid = [&](const std::string& key, const std::string& owner) {
        return facilities.findIf([&](const VenueFacilityRecord& f){
            return f.facilityKey() == key && f.ownerId == owner;
        }) != nullptr;
    };
    for (auto* n = fields.get_head(); n; n = n->next)
        if (!valid(n->data.facilityKey(), n->data.ownerId)) {
            error = "Sân tham chiếu cơ sở không tồn tại: " + n->data.fieldId; return false;
        }
    for (auto* n = prices.get_head(); n; n = n->next)
        if (!valid(n->data.facilityKey(), n->data.ownerId)) {
            error = "Bảng giá tham chiếu cơ sở không tồn tại."; return false;
        }
    return repository_.ensureFacilityCatalog(facilities, error) && repository_.seedIfNeeded(error);
}
