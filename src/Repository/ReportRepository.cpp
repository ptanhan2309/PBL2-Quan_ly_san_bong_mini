#include "Repository/ReportRepository.h"

#include "Repository/VenueRepository.h"
#include "Service/AvailabilityService.h"

ReportRepository::ReportRepository(VenueRepository& venueRepository)
    : venue_repository_(venueRepository) {}

bool ReportRepository::loadFields(
    LinkedList<ReportFieldRecord>& fields,
    std::string& error
) const {
    LinkedList<VenueFieldRecord> venueFields;
    LinkedList<VenuePriceRecord> prices; LinkedList<VenueFacilityRecord> facilities;
    if(!venue_repository_.loadFacilities(facilities,error))return false;
    if (!venue_repository_.loadFields(venueFields, error) ||
        !venue_repository_.loadPrices(prices, error)) return false;
    fields.clear();
    for (auto* node = venueFields.get_head(); node != nullptr;
         node = node->next) {
        const VenueFieldRecord& record = node->data;
        ReportFieldRecord field;
        field.fieldId = record.fieldId;
        field.ownerUserId = record.ownerId;
        field.facilityId = record.facilityKey();
        field.name = record.name;
        field.size = record.size;
        field.underMaintenance = record.status != 0;
        field.status = record.status;
        field.rules = record.rules;
        const auto* facility=facilities.findIf([&](const auto& f){return f.facilityKey()==record.facilityKey();});
        for (auto* priceNode = prices.get_head(); priceNode != nullptr;
             priceNode = priceNode->next) {
            const VenuePriceRecord& price = priceNode->data;
            if (price.facilityKey() != record.facilityKey() ||
                price.fieldSize != record.size || price.durationMinutes <= 0 || !facility ||
                (price.durationMinutes==60&&!facility->allows60Minutes)||(price.durationMinutes==90&&!facility->allows90Minutes) ||
                AvailabilityService::minutes(price.startTime)<AvailabilityService::minutes(facility->openTime) ||
                AvailabilityService::minutes(price.startTime)+price.durationMinutes>AvailabilityService::minutes(facility->closeTime) ||
                (AvailabilityService::minutes(price.startTime)-AvailabilityService::minutes(facility->openTime))%30!=0) {
                continue;
            }
            const long long hourlyPrice =
                price.priceVnd * 60 / price.durationMinutes;
            if (field.hourlyRateVnd == 0 ||
                hourlyPrice < field.hourlyRateVnd) {
                field.hourlyRateVnd = hourlyPrice;
            }
        }
        fields.push_back(field);
    }
    return true;
}

bool ReportRepository::saveFields(
    const LinkedList<ReportFieldRecord>& fields,
    std::string& error
) const {
    LinkedList<VenueFieldRecord> records;
    for (auto* node = fields.get_head(); node != nullptr; node = node->next) {
        const ReportFieldRecord& field = node->data;
        records.push_back({field.fieldId, field.ownerUserId, field.name,
                           field.size, field.status != 0 ? field.status : (field.underMaintenance ? 2 : 0),
                           field.rules, field.facilityId});
    }
    return venue_repository_.saveFields(records, error);
}

bool ReportRepository::loadBookings(
    LinkedList<ReportBookingRecord>& bookings,
    std::string& error
) const {
    LinkedList<VenueBookingRecord> venueBookings;
    LinkedList<VenueFieldRecord> fields;
    if (!venue_repository_.loadBookings(venueBookings, error) ||
        !venue_repository_.loadFields(fields, error)) return false;
    bookings.clear();
    for (auto* node = venueBookings.get_head(); node != nullptr;
         node = node->next) {
        const VenueBookingRecord& record = node->data;
        ReportBookingRecord booking;
        booking.bookingId = record.bookingId;
        booking.fieldId = record.fieldId;
        booking.ownerUserId = record.ownerId;
        const auto* field = fields.findIf([&](const VenueFieldRecord& f){
            return f.fieldId == record.fieldId && f.ownerId == record.ownerId;
        });
        booking.facilityId = field ? field->facilityKey() : record.ownerId;
        booking.customerId = record.customerId;
        booking.customerName = record.customerName;
        booking.customerPhone = record.customerPhone;
        booking.date = record.date;
        booking.startTime = record.startTime;
        booking.endTime = record.endTime;
        booking.durationMinutes = record.durationMinutes;
        booking.timeSlot = booking.startTime + " - " + booking.endTime;
        booking.amountVnd = record.priceVnd;
        booking.status = record.status;
        booking.reason = record.reason;
        bookings.push_back(booking);
    }
    return true;
}

bool ReportRepository::saveBookings(
    const LinkedList<ReportBookingRecord>& bookings,
    std::string& error
) const {
    LinkedList<VenueBookingRecord> records;
    for (auto* node = bookings.get_head(); node != nullptr; node = node->next) {
        const ReportBookingRecord& booking = node->data;
        records.push_back({booking.bookingId, booking.fieldId,
                           booking.ownerUserId, booking.customerId,
                           booking.customerName, booking.customerPhone,
                           booking.date, booking.startTime, booking.endTime,
                           booking.durationMinutes, booking.amountVnd,
                           booking.status, booking.reason});
    }
    return venue_repository_.saveBookings(records, error);
}

bool ReportRepository::loadTournaments(LinkedList<Tournament>& tournaments,std::string& error) const {
    return venue_repository_.loadTournaments(tournaments,error);
}
