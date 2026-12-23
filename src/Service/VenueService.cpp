#include "Service/VenueService.h"

VenueService::VenueService(const VenueRepository& repository)
    : repository_(repository), pricing_service_(repository) {}

bool VenueService::initializeStorage(std::string& error) const {
    if (!repository_.migrateLegacyData(error)) return false;
    return repository_.seedIfNeeded(error);
}
