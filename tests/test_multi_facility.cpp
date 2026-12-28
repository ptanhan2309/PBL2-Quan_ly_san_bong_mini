#include <cassert>
#include <iostream>
#include <filesystem>
#include "Storage/FileManager.h"
#include "Repository/VenueRepository.h"
#include "Repository/ReportRepository.h"
#include "Service/VenueService.h"
#include "Service/SuggestionService.h"
#include "Service/ReportService.h"
#include "test_date_helpers.h"

int main() {
    FileManager fm;
    VenueRepository repo(fm);
    VenueService service(repo);
    std::string err;
    auto check = [&](bool ok) { if (!ok) std::cerr << err << '\n'; assert(ok); };
    check(service.initializeStorage(err));
    LinkedList<VenueFieldRecord> oldFields, fields;
    LinkedList<VenueBookingRecord> oldBookings, bookings;
    check(repo.loadFields(oldFields, err)); check(repo.loadBookings(oldBookings, err));
    LinkedList<VenueFacilityRecord> facilities;
    check(repo.loadFacilities(facilities, err));

    for (auto* n = oldFields.get_head(); n; n = n->next) {
        const auto& field = n->data;

        assert(facilities.findIf(
            [&](const VenueFacilityRecord& facility) {
                return facility.facilityKey() == field.facilityKey()
                    && facility.ownerId == field.ownerId;
            }
        ) != nullptr);
    }

    VenueFacilityRecord f;
    f.name = "Cơ sở mới 1"; f.address = "Đà Nẵng"; f.phone = "0901234567";
    f.openTime = "08:00"; f.closeTime = "20:00";
    const int counts[] = {2, 1, 1};
    const int none[] = {0, 0, 0};
    const long long rates[] = {150000, 250000, 450000};
    std::string a, b;
    LinkedList<std::string> aFields, bFields;
    assert(!service.createFacility("US01", f, none, rates, "", a, aFields, err));
    check(service.createFacility("US01", f, counts, rates, "Quy định A", a, aFields, err));
    assert(a != "US01" && aFields.size() == 4);
    f.name = "Cơ sở mới 2"; f.openTime = "10:00"; f.closeTime = "21:00";
    const long long ratesB[] = {350000, 450000, 550000};
    check(service.createFacility("US01", f, counts, ratesB, "Quy định B", b, bFields, err));
    assert(b != a && bFields.size() == 4);
    auto fieldA = aFields.get_head()->data, fieldB = bFields.get_head()->data;
    assert(fieldA != fieldB);
    check(service.getFields(a, 0, true, fields, err)); assert(fields.size() == 4);
    for (auto* n = fields.get_head(); n; n = n->next) assert(n->data.facilityKey() == a && n->data.ownerId == "US01");
    check(service.getFields(b, 0, true, fields, err)); assert(fields.size() == 4);
    LinkedList<std::string> created;
    assert(!service.addFields("US09", a, 5, 1, "", created, err));
    check(service.addFields("US01", a, 5, 1, "", created, err));
    check(service.getFields(a, 0, true, fields, err)); assert(fields.size() == 5);
    check(service.getFields(b, 0, true, fields, err)); assert(fields.size() == 4);

    long long pA = 0, pB = 0;
    check(service.getMatrixPrice(a, 5, 60, "10:00", pA, err));
    check(service.getMatrixPrice(b, 5, 60, "10:00", pB, err));
    assert(pA == 150000 && pB == 350000);
    assert(!service.setFieldPrice("US09", 5, 60, "10:00", 1, err, false, a));
    check(service.setFieldPrice("US01", 5, 60, "10:00", 190000, err, false, a));
    check(service.getMatrixPrice(a, 5, 60, "10:00", pA, err));
    check(service.getMatrixPrice(b, 5, 60, "10:00", pB, err));
    assert(pA == 190000 && pB == 350000);
    assert(!service.updateFacilityHours("US09", "07:00", "20:00", true, true, err, a));
    check(service.updateFacilityHours("US01", "07:00", "20:00", true, true, err, a));
    LinkedList<VenueSlotRecord> slots;
    check(service.getFacilitySlots(a, slots, err, 60)); assert(slots.get_head()->data.startTime == "07:00");
    check(service.getFacilitySlots(b, slots, err, 60)); assert(slots.get_head()->data.startTime == "10:00");

    VenueBookingRequest req;
    req.customerId = "US02"; req.customerName = "Khách"; req.customerPhone = "0909876543";
    req.date = TestDates::isoAfterDays(2); req.startTime = "10:00"; req.durationMinutes = 60;
    req.fieldId = fieldA;
    std::string bookingA, bookingB;
    check(service.createBooking(req, bookingA, err)); req.fieldId = fieldB;
    check(service.createBooking(req, bookingB, err));
    assert(bookingA != bookingB);
    std::string rejected;
    assert(!service.createBooking(req, rejected, err));
    assert(!service.setFacilityActive("US01", b, false, err));
    assert(!service.updateFacilityHours("US01", "11:00", "21:00", true, true, err, b));

    SuggestionService suggestions(repo); LinkedList<SlotSuggestion> result;
    SuggestionRequest sr{a, fieldA, 5, req.date, "10:00", 60};
    check(suggestions.suggest(sr, result, err));
    check(service.getFields(a, 5, false, fields, err));
    for (auto* n = result.get_head(); n; n = n->next)
        assert(fields.findIf([&](const VenueFieldRecord& f){ return f.fieldId == n->data.fieldId; }));

    ReportRepository reports(repo); ReportService report(reports);
    ReportDashboardMetrics total, onlyA, onlyB;
    LinkedList<ReportRevenueDay> days; LinkedList<ReportBookingRecord> recent;
    check(report.buildOwnerDashboard("US01", total, days, recent, err));
    check(report.buildOwnerDashboard("US01", onlyA, days, recent, err, a));
    check(report.buildOwnerDashboard("US01", onlyB, days, recent, err, b));
    assert(onlyA.totalFields == 5 && onlyB.totalFields == 4 && total.totalFields >= 9);

    check(repo.loadBookings(bookings, err));
    assert(bookings.size() == oldBookings.size() + 2);
    bookings.forEach([&](VenueBookingRecord& booking) {
        if (booking.bookingId == bookingA || booking.bookingId == bookingB) booking.status = "CANCELLED";
    });
    check(repo.saveBookings(bookings, err));
    assert(!service.setFacilityActive("US09", b, false, err));
    check(service.setFacilityActive("US01", b, false, err));
    check(service.getFields(b, 0, false, fields, err)); assert(fields.isEmpty());
    check(service.getFields(b, 0, true, fields, err)); assert(fields.size() == 4);
    assert(!service.createBooking(req, rejected, err));
    VenueRepository reopened(fm); VenueService restarted(reopened);
    check(restarted.initializeStorage(err)); check(restarted.initializeStorage(err));
    check(restarted.getFields(a, 0, true, fields, err)); assert(fields.size() == 5);
    check(restarted.getFields(b, 0, true, fields, err)); assert(fields.size() == 4);
    check(reopened.loadBookings(bookings, err)); assert(bookings.size() == oldBookings.size() + 2);
    check(restarted.setFacilityActive("US01", b, true, err));
    check(restarted.getFields(b, 0, false, fields, err)); assert(fields.size() == 4);
    assert(!std::filesystem::exists("data/facility-create.pending"));
    // Mô phỏng mất điện giữa các lần ghi, lần khởi động kế tiếp phục hồi đủ ba file.
    LinkedList<std::string> marker;
    for (const std::string path : {"data/fields.txt", "data/prices.txt", "data/facilities.txt"}) {
        check(fm.backupFile(path, path + ".facility-create.bak", err));
        marker.push_back("1");
    }
    check(fm.writeAllLines("data/facility-create.pending", marker, err));
    LinkedList<std::string> broken; broken.push_back("invalid");
    check(fm.writeAllLines("data/fields.txt", broken, err));
    check(restarted.initializeStorage(err));
    check(restarted.getFields(a, 0, true, fields, err)); assert(fields.size() == 5);
    check(restarted.getFields(b, 0, true, fields, err)); assert(fields.size() == 4);
    assert(!std::filesystem::exists("data/facility-create.pending"));
    std::cout << "PASS: multi-facility, authorization, price/hour isolation, booking, report, history and restart\n";
}
