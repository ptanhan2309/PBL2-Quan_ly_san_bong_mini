#pragma once

#include <string>

// LÝ DO CHỌN: Tách các bản ghi sân dùng chung khỏi repository để những tầng nghiệp vụ
// có thể dùng chung kiểu dữ liệu mà không phụ thuộc trực tiếp vào cách lưu trữ.
struct VenueFacilityRecord {
    std::string ownerId;
    std::string name;
    std::string address;
    std::string phone;
    std::string openTime;
    std::string closeTime;
    bool allows60Minutes = true;
    bool allows90Minutes = true;
    // LÝ DO CHỌN: mã chủ cũ là khóa cơ sở mặc định; mã CS-* dành cho cơ sở mới.
    std::string facilityId{};
    bool active = true;
    const std::string& facilityKey() const { return facilityId.empty() ? ownerId : facilityId; }
};

struct VenueFieldRecord {
    std::string fieldId;
    std::string ownerId;
    std::string name;
    int size = 5;
    int status = 0;
    std::string rules;
    std::string facilityId{};
    const std::string& facilityKey() const { return facilityId.empty() ? ownerId : facilityId; }
};

struct VenuePriceRecord {
    std::string ownerId;
    int fieldSize = 5;
    int durationMinutes = 60;
    std::string startTime;
    long long priceVnd = 0;
    std::string facilityId{};
    const std::string& facilityKey() const { return facilityId.empty() ? ownerId : facilityId; }
};

struct VenueBookingRecord {
    std::string bookingId;
    std::string fieldId;
    std::string ownerId;
    std::string customerId;
    std::string customerName;
    std::string customerPhone;
    std::string date;
    std::string startTime;
    std::string endTime;
    int durationMinutes = 60;
    long long priceVnd = 0;
    std::string status;
    std::string reason{};
};

// LÝ DO CHỌN: Tách dữ liệu đường dẫn ảnh khỏi GUI để Repository quản lý lưu trữ.
struct VenueFieldImageRecord {
    std::string fieldId;
    std::string path;
};
