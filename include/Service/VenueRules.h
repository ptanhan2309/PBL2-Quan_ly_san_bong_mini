#pragma once

#include <string>

#include "Core/LinkedList.h"
#include "Venue/VenueRecords.h"

// LÝ DO CHỌN: Gom các quy tắc thuần về sân vào Service để dùng chung, không trộn với lưu trữ.
namespace VenueRules {

bool isCancelled(const std::string& status);
bool isValidFieldSize(int size);
bool isValidDuration(int duration);
bool findPrice(const LinkedList<VenuePriceRecord>& prices,
               const std::string& facilityId,
               int fieldSize,
               int duration,
               const std::string& startTime,
               long long& amount);

}  // namespace VenueRules
