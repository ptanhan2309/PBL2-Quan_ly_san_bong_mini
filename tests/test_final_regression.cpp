#include <cassert>
#include <iostream>
#include "Storage/FileManager.h"
#include "Storage/BookingTransaction.h"
#include "Repository/VenueRepository.h"
#include "Repository/BookingRepository.h"
#include "Repository/CustomerRepository.h"
#include "Repository/TournamentRepository.h"
#include "Service/CustomerService.h"
#include "Service/BookingService.h"
#include "Service/TournamentService.h"
#include "Service/VenueService.h"
#include "test_date_helpers.h"
int main(){
    FileManager fm;VenueRepository repo(fm);VenueService svc(repo);
    std::string e;
    auto ck=[&](bool success){if(!success)std::cerr<<e<<'\n';assert(success);};
    ck(svc.initializeStorage(e));
    VenueFacilityRecord f;f.name="Test";f.address="Test";f.phone="0900000000";f.openTime="08:00";f.closeTime="20:00";f.allows60Minutes=false;f.allows90Minutes=true;
    const int counts[]={0,0,1};const long long rates[]={150000,250000,500000};
    LinkedList<std::string> ids;std::string cs;
    ck(svc.createFacility("US01",f,counts,rates,"",cs,ids,e));const std::string field=ids.get_head()->data;
    long long price=0;ck(svc.getLowestPrice(cs,price,e));assert(price==750000);
    assert(!svc.setFieldPrice("US01",11,60,"03:00",1000,e,false,cs));
    LinkedList<VenuePriceRecord> changes;
    changes.push_back({"US01",11,90,"10:00",800000,cs});changes.push_back({"US01",11,60,"10:00",800000,cs});
    assert(!svc.setPrices("US01",cs,changes,e));ck(svc.getMatrixPrice(cs,11,90,"10:00",price,e));assert(price==750000);
    VenueBookingRequest r;r.customerId="US02";r.customerName="Test";r.customerPhone="0900000000";r.date=TestDates::isoAfterDays(2);r.startTime="10:00";r.durationMinutes=90;r.fieldId=field;r.expectedPriceVnd=1;
    std::string id;assert(!svc.createBooking(r,id,e));r.expectedPriceVnd=750000;ck(svc.createBooking(r,id,e));
    LinkedList<VenueFieldRecord> fields;ck(svc.getFields(cs,0,true,fields,e));auto changed=fields.get_head()->data;changed.size=7;
    assert(!svc.updateField("US01",changed,e));assert(!svc.updateFacilityHours("US01","08:15","20:00",false,true,e,cs));
    LinkedList<VenueBookingRecord> bookings;ck(repo.loadBookings(bookings,e));auto* b=bookings.findIf([&](const auto& x){return x.bookingId==id;});
    b->date=TestDates::isoAfterDays(-2);ck(repo.saveBookings(bookings,e));
    assert(BookingService::effectiveStatus(*b)=="AWAITING_COMPLETION");
    BookingRepository br(repo);CustomerRepository cr(fm);CustomerService customers(cr);BookingService bs(br,customers,svc);
    assert(!bs.ownerResolve("US09",id,true,"",e));ck(bs.ownerResolve("US01",id,true,"",e));
    ck(repo.loadBookings(bookings,e));b=bookings.findIf([&](const auto& x){return x.bookingId==id;});assert(b->status=="NO_SHOW");
    assert(!bs.completeBooking("US01",id,e));
    LinkedList<std::string> added;ck(svc.addFields("US01",cs,11,1,"",added,e));auto dead=added.get_head()->data;
    ck(svc.deleteField("US01",dead,e));ck(svc.addFields("US01",cs,11,1,"",added,e));assert(added.get_head()->data!=dead);
    TournamentRepository tr(fm,repo);TournamentService ts(tr,repo);
    Tournament t("","US02","Audit",field,TestDates::isoAfterDays(3),TestDates::isoAfterDays(4),"",TournamentStatus::REQUESTED,"","Test","10:00 - 11:30");
    std::string tid;ck(ts.guiYeuCauTaoGiai(t,tid,e));assert(!svc.setFacilityActive("US01",cs,false,e));
    assert(!ts.withdraw(tid,"US09",e));ck(ts.withdraw(tid,"US02",e));
    ck(ts.guiYeuCauTaoGiai(t,tid,e));ck(ts.duyetGiaiDau(tid,e,1234567));Tournament saved;
    ck(ts.getTournamentById(tid,saved,e));assert(saved.getPriceVnd()==1234567);
    // Mô phỏng bị tắt giữa giao dịch: nhật ký khôi phục dữ liệu trước khi khởi động.
    LinkedList<std::string> marker;marker.push_back("1");
    for(const std::string path:{"data/bookings.txt","data/customers.txt","data/recorded_bookings.txt"})ck(fm.backupFile(path,path+".booking-change.bak",e));
    ck(fm.writeAllLines("data/booking-change.pending",marker,e));
    LinkedList<std::string> broken;broken.push_back("invalid");
    ck(fm.writeAllLines("data/bookings.txt",broken,e));ck(BookingTransaction::recover(e));ck(repo.loadBookings(bookings,e));
    assert(bookings.findIf([&](const auto& x){return x.bookingId==id;})->status=="NO_SHOW");
    std::cout<<"PASS: valid prices, atomic batch, quote, field type, hours, owner no-show, permanent IDs, tournament price and recovery\n";
}
