#pragma once

#include <string>

#include "Core/AVLTree.h"
#include "Core/HashTable.h"
#include "Core/LinkedList.h"
#include "Tournament/Tournament.h"
#include "Venue/VenueRecords.h"

// LÝ DO CHỌN: Chỉ mục sống cùng VenueRepository, giữ một cây theo sân-ngày
// để tra cứu xung đột O(log n) trung bình thay vì quét toàn bộ lịch mỗi lần.
class ScheduleIndex {
public:
    struct Interval {
        int end;
        std::string id;
    };

    struct Busy {
        int start;
        int end;
    };

    ScheduleIndex() = default;
    ~ScheduleIndex() noexcept;

    ScheduleIndex(const ScheduleIndex&) = delete;
    ScheduleIndex& operator=(const ScheduleIndex&) = delete;

    // LÝ DO CHỌN: Dựng chỉ mục tạm rồi hoán đổi khi hợp lệ, giữ nguyên index cũ nếu dữ liệu lỗi.
    // Chi phí O(n log n) trung bình theo số khoảng và O(n) bộ nhớ.
    bool rebuild(const LinkedList<VenueBookingRecord>& bookings,
                 const LinkedList<Tournament>& tournaments,
                 std::string& error);

    // LÝ DO CHỌN: Tìm khoảng có start lớn nhất nhỏ hơn end; với lịch không chồng lấn,
    // chỉ cần kiểm tra end của khoảng đó. Tra cứu O(log n) trung bình.
    bool hasConflict(const std::string& fieldId,
                     const std::string& date,
                     int start,
                     int end,
                     std::string& conflictId) const;

    // Các khoảng bận của một sân trong ngày, theo giờ tăng dần. O(n).
    void collectBusy(const std::string& fieldId, const std::string& date,
                     LinkedList<Busy>& out) const;

    // LÝ DO CHỌN: Dùng chung cách diễn giải giờ và trạng thái với AvailabilityService.
    // minutes/reservesTime: O(1); parseInterval: O(k) theo độ dài chuỗi.
    static int minutes(const std::string& time);
    static bool reservesTime(TournamentStatus status) noexcept;
    static bool parseInterval(const std::string& text, int& start, int& end);

    void clear() noexcept;
    void swap(ScheduleIndex& other) noexcept;

private:
    using Tree = AVLTree<int, Interval>;

    static std::string makeKey(const std::string& fieldId,
                               const std::string& date);
    static bool nextDate(std::string& date);
    bool insertInterval(const std::string& fieldId,
                        const std::string& date,
                        int start,
                        int end,
                        const std::string& id);

    // LÝ DO CHỌN: Mỗi cây được cấp phát riêng; con trỏ vẫn ổn định khi HashTable rehash.
    // clear() thu hồi từng cây; tra cứu khóa O(1) trung bình.
    HashTable<std::string, Tree*> trees_;
};
