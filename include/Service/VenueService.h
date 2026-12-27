#pragma once

#include <string>

#include "Core/LinkedList.h"
#include "Repository/VenueRepository.h"
#include "Service/VenuePricingService.h"

struct VenueSlotRecord {
    std::string startTime;
    std::string endTime;
    std::string bookingId;
    long long priceVnd = 0;
    bool available = false;
    bool past = false;
};

struct VenueBookingRequest {
    std::string bookingId;
    std::string customerId;
    std::string customerName;
    std::string customerPhone;
    std::string fieldId;
    std::string date;
    std::string startTime;
    int durationMinutes = 60;
    long long expectedPriceVnd = -1; // -1: yêu cầu cũ không có báo giá
};

// LÝ DO CHỌN: VenueService gom các quy tắc tra cứu, phân quyền và đặt ca ở
// tầng nghiệp vụ; Facade chỉ chuyển tiếp yêu cầu từ GUI.
class VenueService {
public:
    explicit VenueService(const VenueRepository& repository);

    bool initializeStorage(std::string& error) const;
    int getFacilitySlotDuration(const std::string& facilityId, std::string& error) const;
    bool getFacilitySlots(const std::string& facilityId,
                          LinkedList<VenueSlotRecord>& outSlots,
                          std::string& error, int duration = 0) const;
    bool getPriceMatrix(LinkedList<VenuePriceRecord>& prices,
                        std::string& error) const;
    bool loadFieldImages(LinkedList<VenueFieldImageRecord>& records,
                         std::string& error) const;
    bool saveFieldImages(const LinkedList<VenueFieldImageRecord>& records,
                         std::string& error) const;
    bool getMatrixPrice(const std::string& facilityId, int fieldSize,
                        int durationMinutes, const std::string& startTime,
                        long long& outPrice, std::string& error) const;
    bool getFacilities(LinkedList<VenueFacilityRecord>& facilities,
                       std::string& error) const;
    bool getLowestPrice(const std::string& facilityId, long long& priceVnd,
                        std::string& error) const;
    bool getFields(const std::string& facilityId, int fieldSize,
                   bool includeUnavailable,
                   LinkedList<VenueFieldRecord>& fields,
                   std::string& error) const;
    bool getSlots(const std::string& fieldId, const std::string& date,
                  int durationMinutes, LinkedList<VenueSlotRecord>& slots,
                  std::string& error, bool allowPastDate = false) const;
    bool setPrices(const std::string& owner, const std::string& facility,
                   const LinkedList<VenuePriceRecord>& changes, std::string& error) const;
    bool setFieldPrice(const std::string& requesterOwnerId, int fieldSize,
                       int durationMinutes, const std::string& startTime,
                       long long priceVnd, std::string& error,
                       bool allStarts = false, const std::string& facilityId = "") const;
    bool updateFacilityHours(const std::string& requesterOwnerId,
                             const std::string& openTime,
                             const std::string& closeTime,
                             bool allows60Minutes,
                             bool allows90Minutes,
                             std::string& error, const std::string& facilityId = "") const;
    bool createFacility(const std::string& requesterOwnerId, VenueFacilityRecord facility,
                        const int (&counts)[3], const long long (&rates)[3],
                        const std::string& rules, std::string& outFacilityId,
                        LinkedList<std::string>& outFields, std::string& error) const;
    bool setFacilityActive(const std::string& requesterOwnerId, const std::string& facilityId,
                           bool active, std::string& error) const;
    bool addFields(const std::string& requesterOwnerId, const std::string& facilityId,
                   int size, int count, const std::string& rules,
                   LinkedList<std::string>& outFields, std::string& error) const;
    bool createField(const std::string& requesterOwnerId,
                     const VenueFieldRecord& field,
                     std::string& error) const;
    bool updateField(const std::string& requesterOwnerId,
                     const VenueFieldRecord& field,
                     std::string& error) const;
    bool deleteField(const std::string& requesterOwnerId,
                     const std::string& fieldId,
                     std::string& error) const;
    bool createBookings(const LinkedList<VenueBookingRequest>& requests,
                        LinkedList<std::string>& ids, std::string& error) const;
    bool createBooking(const VenueBookingRequest& request,
                       std::string& bookingId,
                       std::string& error) const;

private:
    bool prepareBooking(const VenueBookingRequest& request,
                         const LinkedList<VenueFacilityRecord>& facilities,
                         const LinkedList<VenueFieldRecord>& fields,
                         const LinkedList<VenuePriceRecord>& prices,
                         LinkedList<VenueBookingRecord>& bookings,
                         std::string& id, std::string& error) const;
    const VenueRepository& repository_;
    VenuePricingService pricing_service_;
};
