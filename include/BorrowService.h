#ifndef BORROW_SERVICE_H
#define BORROW_SERVICE_H

#include <string>
#include "Library.h"
#include "BorrowTicket.h"
#include "Result.h"

// Mượn – trả sách, tính tiền phạt (FR-L)
class BorrowService {
    Library& lib;

    void addTransaction(int type, const BorrowTicket& t, const Date& date, long amount);

public:
    explicit BorrowService(Library& l) : lib(l) {}

    static const char* statusName(int status);

    // Ràng buộc FR-L-03: (a) độc giả tồn tại (b) thẻ còn hạn, không khóa (c) không có phiếu quá hạn
    // (d) chưa vượt số sách tối đa (e) sách tồn tại và còn (f) không mượn trùng cuốn đang mượn
    Result checkConstraints(const std::string& cmnd, const std::string& isbn, const Date& today);
    Result borrow(const std::string& cmnd, const std::string& isbn, const Date& date, std::string* ticketId = nullptr);
    Result returnBook(const std::string& ticketId, const Date& returnDate);
    Result returnByReaderBook(const std::string& cmnd, const std::string& isbn, const Date& returnDate);
    long   calcFine(const BorrowTicket& t, const Date& returnDate) const;
    int    refreshOverdue(const Date& today);        // trả về số phiếu vừa chuyển sang quá hạn
    int    activeCount(const std::string& cmnd);     // số sách đang mượn của một độc giả
    BorrowTicket* findTicket(const std::string& ticketId);

    // visit(const BorrowTicket&) cho phiếu chưa trả; cmnd rỗng = tất cả độc giả
    template <typename F>
    void listActive(const std::string& cmnd, F visit) {
        lib.tickets.forEach([&](const BorrowTicket& t) {
            if (t.status != TICKET_RETURNED && (cmnd.empty() || cmnd == t.cmnd)) visit(t);
        });
    }

    template <typename F>
    void listOverdue(F visit) {
        lib.tickets.forEach([&](const BorrowTicket& t) {
            if (t.status == TICKET_OVERDUE) visit(t);
        });
    }

    // Lịch sử giao dịch lọc theo CMND / ISBN (rỗng = bỏ qua) và khoảng ngày [from, to]
    template <typename F>
    void history(const std::string& cmnd, const std::string& isbn, const Date& from, const Date& to, F visit) {
        for (int i = 0; i < lib.history.size(); ++i) {
            const Transaction& tr = lib.history[i];
            if (!cmnd.empty() && cmnd != tr.cmnd) continue;
            if (!isbn.empty() && isbn != tr.isbn) continue;
            if (tr.date < from || to < tr.date) continue;
            visit(tr);
        }
    }
};

#endif
