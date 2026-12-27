#include "Storage/BookingTransaction.h"
#include "Storage/FileManager.h"
#include <filesystem>
namespace {
const char* paths[]={"data/bookings.txt","data/customers.txt","data/recorded_bookings.txt"};
const char* marker="data/booking-change.pending";
std::string backup(const char* path){return std::string(path)+".booking-change.bak";}
bool clear(std::string& error){
    std::error_code ec;std::filesystem::remove(marker,ec);
    if(ec){error="Không xóa được nhật ký giao dịch đặt sân.";return false;}return true;
}
}
bool BookingTransaction::recover(std::string& error){
    FileManager fm;LinkedList<std::string> lines;
    const auto st=fm.readAllLinesWithStatus(marker,lines,error);
    if(st==FileReadStatus::NotFound)return true;
    if(st!=FileReadStatus::Loaded||lines.size()!=1||lines.get_head()->data!="1"){error="Nhật ký đơn đặt không hợp lệ.";return false;}
    for(const auto* path:paths){
        LinkedList<std::string> probe;
        if(fm.readAllLinesWithStatus(backup(path),probe,error)!=FileReadStatus::Loaded){error="Thiếu bản sao giao dịch đơn đặt.";return false;}
    }
    for(const auto* path:paths)if(!fm.restoreFile(backup(path),path,error))return false;
    return clear(error);
}
bool BookingTransaction::begin(std::string& error){
    FileManager fm;LinkedList<std::string> lines;
    if(fm.readAllLinesWithStatus(marker,lines,error)!=FileReadStatus::NotFound){error="Còn giao dịch chưa phục hồi; hãy khởi động lại.";return false;}
    for(const auto* path:paths)if(!fm.backupFile(path,backup(path),error))return false;
    lines.push_back("1");active_=fm.writeAllLines(marker,lines,error);return active_;
}
bool BookingTransaction::commit(std::string& error){
    if(!clear(error))return false;
    active_=false;return true;
}
BookingTransaction::~BookingTransaction(){if(active_){std::string error;recover(error);}}
