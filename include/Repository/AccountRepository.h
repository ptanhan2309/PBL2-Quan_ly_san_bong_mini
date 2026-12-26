#pragma once

#include <memory>
#include <string>
#include "Core/LinkedList.h"

class User;
class FileManager;

// LÝ DO CHỌN: AccountRepository đọc và ghi danh sách tài khoản từ data/accounts.txt.
class AccountRepository {
private:
    FileManager& file_manager_;

public:
    explicit AccountRepository(FileManager& fileManager);
    bool load(LinkedList<std::shared_ptr<User>>& accounts, std::string& error) const;
    bool save(const LinkedList<std::shared_ptr<User>>& accounts, std::string& error) const;
};
