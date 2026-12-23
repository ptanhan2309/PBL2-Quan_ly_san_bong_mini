#pragma once

#include <cstdio>
#include <ctime>
#include <stdexcept>
#include <string>

#include "Core/DateTime.h"

namespace TestDates {

// LÝ DO CHỌN: Dùng ngày tương đối để test nghiệp vụ ngày tương lai không hết hạn theo thời gian.
inline std::string addDays(const std::string& isoDate, int days) {
    if (!DateTime::isValidDate(isoDate)) {
        throw std::invalid_argument("Ngày gốc kiểm thử không hợp lệ.");
    }

    std::tm date = {};
    date.tm_year = std::stoi(isoDate.substr(0, 4)) - 1900;
    date.tm_mon = std::stoi(isoDate.substr(5, 2)) - 1;
    date.tm_mday = std::stoi(isoDate.substr(8, 2)) + days;
    date.tm_hour = 12;

    if (std::mktime(&date) == static_cast<std::time_t>(-1)) {
        throw std::runtime_error("Không thể tính ngày tương đối cho kiểm thử.");
    }

    char result[11];
    std::snprintf(
        result,
        sizeof(result),
        "%04d-%02d-%02d",
        date.tm_year + 1900,
        date.tm_mon + 1,
        date.tm_mday
    );
    return result;
}

inline std::string toDayMonthYear(const std::string& isoDate) {
    if (!DateTime::isValidDate(isoDate)) {
        throw std::invalid_argument("Ngày kiểm thử không hợp lệ.");
    }
    return isoDate.substr(8, 2) + "/" + isoDate.substr(5, 2) + "/" +
           isoDate.substr(0, 4);
}

inline std::string isoAfterDays(int days) {
    return addDays(DateTime::today(), days);
}

inline std::string dayMonthYearAfterDays(int days) {
    return toDayMonthYear(isoAfterDays(days));
}

}  // namespace TestDates
