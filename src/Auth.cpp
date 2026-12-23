#include "Auth.h"
#include "Library.h"
#include "Logger.h"
#include "Utils.h"

#include <cstring>

namespace {
    const char* const SALT = "LibMgmt#2026";
    const int MIN_PASSWORD = 6;

    // Bảng quyền tĩnh: [vai trò][thao tác]
    const bool PERMISSIONS[3][9] = {
        //  data   borrow stats  search own    backup restore accounts password
        {   true,  true,  true,  true,  true,  true,  true,   true,    true },   // Admin
        {   true,  true,  true,  true,  true,  true,  false,  false,   true },   // Thủ thư
        {   false, false, false, true,  true,  false, false,  false,   true },   // Độc giả
    };

    bool validUsername(const std::string& u) {
        if (u.size() < 3 || u.size() > (size_t)USERNAME_LEN) return false;
        for (size_t i = 0; i < u.size(); ++i) {
            char c = u[i];
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.')) return false;
        }
        return true;
    }
}

const char* Auth::roleName(int role) {
    switch (role) {
        case ROLE_ADMIN:     return "Admin";
        case ROLE_LIBRARIAN: return "Thu thu";
        case ROLE_READER:    return "Doc gia";
        default:             return "?";
    }
}

unsigned long long Auth::hashPassword(const std::string& password) {
    std::string s = std::string(SALT) + password;
    unsigned long long h = 1469598103934665603ULL;          // FNV-1a 64 bit
    for (size_t i = 0; i < s.size(); ++i) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

Account Auth::makeAccount(const std::string& username, const std::string& password, int role, const std::string& cmnd) {
    Account a;
    memset(&a, 0, sizeof a);
    Utils::copyStr(a.username, username, USERNAME_LEN);
    a.passwordHash = hashPassword(password);
    a.role = role;
    Utils::copyStr(a.cmnd, cmnd, CMND_LEN);
    return a;
}

Result Auth::addAccount(Library& lib, const Account& a) {
    if (!validUsername(a.username)) return Result::fail("Ten dang nhap 3-20 ky tu: a-z, 0-9, '_' hoac '.'");
    if (a.role < ROLE_ADMIN || a.role > ROLE_READER) return Result::fail("Vai tro khong hop le");
    if (a.role == ROLE_READER && !lib.readers.find(a.cmnd)) return Result::fail("Tai khoan doc gia phai gan voi CMND da co");
    if (!lib.accounts.insert(a.username, a)) return Result::fail(std::string("Da ton tai tai khoan ") + a.username);
    lib.markDirty();
    Logger::log("ADD_ACCOUNT", a.username);
    return Result::success(std::string("Da tao tai khoan ") + a.username);
}

Result Auth::changePassword(Library& lib, const std::string& username, const std::string& oldPw, const std::string& newPw) {
    Account* a = lib.accounts.find(username);
    if (!a || a->passwordHash != hashPassword(oldPw)) return Result::fail("Mat khau cu khong dung");
    return resetPassword(lib, username, newPw);
}

Result Auth::resetPassword(Library& lib, const std::string& username, const std::string& newPw) {
    Account* a = lib.accounts.find(username);
    if (!a) return Result::fail("Khong tim thay tai khoan " + username);
    if ((int)newPw.size() < MIN_PASSWORD) return Result::fail("Mat khau toi thieu " + std::to_string(MIN_PASSWORD) + " ky tu");
    a->passwordHash = hashPassword(newPw);
    lib.markDirty();
    Logger::log("PASSWORD", username);
    return Result::success("Da doi mat khau cho " + username);
}

Result Auth::removeAccount(Library& lib, const std::string& username, const std::string& current) {
    if (username == current) return Result::fail("Khong the tu xoa tai khoan dang dang nhap");
    Account* a = lib.accounts.find(username);
    if (!a) return Result::fail("Khong tim thay tai khoan " + username);
    if (a->role == ROLE_ADMIN) {
        int admins = 0;
        lib.accounts.forEach([&](const std::string&, Account& x) { admins += x.role == ROLE_ADMIN; });
        if (admins <= 1) return Result::fail("Phai con it nhat 1 tai khoan Admin");
    }
    lib.accounts.remove(username);
    lib.markDirty();
    Logger::log("REMOVE_ACCOUNT", username);
    return Result::success("Da xoa tai khoan " + username);
}

bool Auth::check(Library& lib, const std::string& username, const std::string& password, Session& out) {
    Account* a = lib.accounts.find(username);
    bool ok = a && a->passwordHash == hashPassword(password);
    Logger::log("LOGIN", username, ok);
    if (!ok) return false;
    out.loggedIn = true;
    out.username = a->username;
    out.role = a->role;
    out.cmnd = a->cmnd;
    Logger::setUser(a->username);
    return true;
}

bool Auth::can(const Session& session, Action action) {
    if (!session.loggedIn || session.role < 0 || session.role > 2) return false;
    return PERMISSIONS[session.role][action];
}

void Auth::ensureDefaultAccounts(Library& lib) {
    if (lib.accounts.size() > 0) return;
    lib.accounts.insert("admin", makeAccount("admin", "admin123", ROLE_ADMIN, ""));
    lib.accounts.insert("thuthu", makeAccount("thuthu", "thuthu123", ROLE_LIBRARIAN, ""));
    lib.markDirty();
    Logger::log("INIT_ACCOUNTS", "admin, thuthu");
}
