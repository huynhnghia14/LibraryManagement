#ifndef AUTH_H
#define AUTH_H

#include <string>
#include "Account.h"
#include "Result.h"

class Library;

// Các nhóm thao tác dùng để phân quyền
enum Action {
    ACT_MANAGE_DATA,          // thêm / sửa / xóa sách, độc giả; import
    ACT_BORROW_RETURN,        // lập phiếu, trả sách, xem mọi phiếu, lịch sử
    ACT_STATISTICS,           // thống kê, xuất báo cáo
    ACT_SEARCH,               // tìm sách, in danh mục, autocomplete, gợi ý
    ACT_VIEW_OWN_TICKETS,     // độc giả xem phiếu của mình
    ACT_BACKUP,
    ACT_RESTORE,
    ACT_MANAGE_ACCOUNTS,      // quản lý tài khoản, xem log
    ACT_CHANGE_PASSWORD
};

struct Session {
    bool loggedIn;
    std::string username;
    int role;                                       // Role
    std::string cmnd;                               // độc giả gắn với tài khoản (nếu có)
};

// Đăng nhập và phân quyền Admin / Thủ thư / Độc giả; mật khẩu lưu dạng băm FNV-1a có salt
class Auth {
public:
    static const char* roleName(int role);
    static unsigned long long hashPassword(const std::string& password);
    static Account makeAccount(const std::string& username, const std::string& password, int role, const std::string& cmnd);
    static Result addAccount(Library& lib, const Account& a);
    static Result changePassword(Library& lib, const std::string& username, const std::string& oldPw, const std::string& newPw);
    static Result resetPassword(Library& lib, const std::string& username, const std::string& newPw);
    static Result removeAccount(Library& lib, const std::string& username, const std::string& current);
    static bool   check(Library& lib, const std::string& username, const std::string& password, Session& out);
    static bool   can(const Session& session, Action action);
    static void   ensureDefaultAccounts(Library& lib);   // lần chạy đầu: admin + thủ thư mặc định
};

#endif
