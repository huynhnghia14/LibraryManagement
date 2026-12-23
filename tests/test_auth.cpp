#include "Auth.h"
#include "Library.h"
#include "ReaderService.h"
#include "Logger.h"

#include <cassert>
#include <iostream>

void testDefaultAccountsAndLogin() {
    Library lib;
    Auth::ensureDefaultAccounts(lib);
    assert(lib.accounts.size() == 2);
    Session s = {};
    assert(Auth::check(lib, "admin", "admin123", s) && s.role == ROLE_ADMIN);
    Session bad = {};
    assert(!Auth::check(lib, "admin", "sai", bad) && !bad.loggedIn);
    assert(!Auth::check(lib, "khongco", "admin123", bad));
    assert(lib.accounts.find("admin")->passwordHash != 0);            // không lưu mật khẩu gốc
}

void testPermissions() {
    Session admin = {true, "a", ROLE_ADMIN, ""}, lib = {true, "t", ROLE_LIBRARIAN, ""}, reader = {true, "d", ROLE_READER, "1"};
    assert(Auth::can(admin, ACT_MANAGE_ACCOUNTS) && Auth::can(admin, ACT_RESTORE));
    assert(Auth::can(lib, ACT_BORROW_RETURN) && !Auth::can(lib, ACT_MANAGE_ACCOUNTS) && !Auth::can(lib, ACT_RESTORE));
    assert(Auth::can(reader, ACT_SEARCH) && Auth::can(reader, ACT_VIEW_OWN_TICKETS));
    assert(!Auth::can(reader, ACT_MANAGE_DATA) && !Auth::can(reader, ACT_BORROW_RETURN) && !Auth::can(reader, ACT_STATISTICS));
    Session none = {false, "", ROLE_ADMIN, ""};
    assert(!Auth::can(none, ACT_SEARCH));
}

void testAccountManagement() {
    Library lib;
    Auth::ensureDefaultAccounts(lib);
    ReaderService rs(lib);
    rs.addReader(rs.makeReader("079012345678", "An", "an@a.com", "0900000000", 0, Date{1, 1, 2026}));
    assert(!Auth::addAccount(lib, Auth::makeAccount("Sai Ten", "123456", ROLE_LIBRARIAN, "")).ok);
    assert(!Auth::addAccount(lib, Auth::makeAccount("docgia", "123456", ROLE_READER, "000")).ok);   // CMND không tồn tại
    assert(Auth::addAccount(lib, Auth::makeAccount("docgia", "123456", ROLE_READER, "079012345678")).ok);
    assert(!Auth::addAccount(lib, Auth::makeAccount("docgia", "123456", ROLE_READER, "079012345678")).ok);

    assert(!Auth::changePassword(lib, "docgia", "sai", "matkhaumoi").ok);
    assert(!Auth::changePassword(lib, "docgia", "123456", "123").ok);   // quá ngắn
    assert(Auth::changePassword(lib, "docgia", "123456", "matkhaumoi").ok);
    Session s = {};
    assert(Auth::check(lib, "docgia", "matkhaumoi", s) && s.cmnd == "079012345678");

    assert(!Auth::removeAccount(lib, "admin", "admin").ok);             // tự xóa
    assert(!Auth::removeAccount(lib, "admin", "thuthu").ok);            // admin cuối cùng
    assert(Auth::removeAccount(lib, "docgia", "admin").ok);
}

int main() {
    Logger::setFile("bin/test_auth.log");
    testDefaultAccountsAndLogin();
    testPermissions();
    testAccountManagement();
    std::cout << "test_auth: passed" << std::endl;
    return 0;
}
