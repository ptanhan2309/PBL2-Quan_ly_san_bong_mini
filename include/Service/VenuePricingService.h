#pragma once

#include <string>

#include "Core/LinkedList.h"
#include "Repository/VenueRepository.h"

// LÝ DO CHỌN: Tách tra cứu và cập nhật bảng giá khỏi VenueService để nó chỉ điều phối.
class VenuePricingService {
private:
    const VenueRepository& repository_;

public:
    explicit VenuePricingService(const VenueRepository& repository);

    bool getMatrixPrice(const std::string& facilityId, int fieldSize,
                        int durationMinutes, const std::string& startTime,
                        long long& outPrice, std::string& error) const;
    bool getPriceMatrix(LinkedList<VenuePriceRecord>& prices,
                        std::string& error) const;
    bool getLowestPrice(const std::string& facilityId, long long& priceVnd,
                        std::string& error) const;
    bool setPrices(const std::string& owner, const std::string& facility,
                   const LinkedList<VenuePriceRecord>& changes, std::string& error) const;
    bool setFieldPrice(const std::string& requesterOwnerId, int fieldSize,
                       int durationMinutes, const std::string& startTime,
                       long long priceVnd, std::string& error,
                       bool allStarts = false, const std::string& facilityId = "") const;
};
