#include "BorrowService.h"
#include "Logger.h"
#include "Utils.h"

#include <cstdio>
#include <cstring>

const char* BorrowService::statusName(int status) {
    switch (status) {
        case TICKET_BORROWING: return "Dang muon";
        case TICKET_RETURNED:  return "Da tra";
        case TICKET_OVERDUE:   return "Qua han";
        default:               return "?";
    }
}

void BorrowService::addTransaction(int type, const BorrowTicket& t, const Date& date, long amount) {
    Transaction tr;
    memset(&tr, 0, sizeof tr);
    tr.id = lib.nextTransId++;
    tr.type = type;
    Utils::copyStr(tr.ticketId, t.id, TICKET_ID_LEN);
    Utils::copyStr(tr.cmnd, t.cmnd, CMND_LEN);
    Utils::copyStr(tr.isbn, t.isbn, ISBN_LEN);
    tr.date = date;
    tr.amount = amount;
    lib.history.pushBack(tr);
}

Result BorrowService::checkConstraints(const std::string& cmnd, const std::string& isbn, const Date& today) {
    Reader* r = lib.readers.find(cmnd);
    if (!r) return Result::fail("Khong tim thay doc gia co CMND " + cmnd);                          // (a)
    if (r->status == READER_LOCKED) return Result::fail("The doc gia dang bi khoa");                  // (b)
    if (r->expDate < today) return Result::fail("The da het han ngay " + r->expDate.toString() + ", can gia han");

    int overdue = lib.tickets.countIf([&](const BorrowTicket& t) {
        return cmnd == t.cmnd && (t.status == TICKET_OVERDUE || (t.status == TICKET_BORROWING && t.dueDate < today));
    });
    if (overdue > 0) return Result::fail("Doc gia dang co " + std::to_string(overdue) + " phieu qua han chua tra"); // (c)

    int limit = lib.config.maxBooks[r->cardType];
    if (activeCount(cmnd) >= limit)
        return Result::fail("Da muon toi da " + std::to_string(limit) + " cuon theo loai the");     // (d)

    Book* b = lib.books.find(isbn);
    if (!b) return Result::fail("Khong tim thay sach co ISBN " + isbn);                             // (e)
    if (b->available <= 0) return Result::fail("Sach da duoc muon het");

    BorrowTicket* dup = lib.tickets.find([&](const BorrowTicket& t) {
        return cmnd == t.cmnd && isbn == t.isbn && t.status != TICKET_RETURNED;
    });
    if (dup) return Result::fail(std::string("Doc gia dang muon chinh cuon nay (phieu ") + dup->id + ")"); // (f)
    return Result::success();
}

Result BorrowService::borrow(const std::string& cmnd, const std::string& isbn, const Date& date, std::string* ticketId) {
    if (!date.isValid()) return Result::fail("Ngay muon khong hop le");
    Result chk = checkConstraints(cmnd, isbn, date);
    if (!chk.ok) {
        Logger::log("BORROW", "cmnd=" + cmnd + " isbn=" + isbn + " (" + chk.message + ")", false);
        return chk;
    }
    Reader* r = lib.readers.find(cmnd);
    Book* b = lib.books.find(isbn);

    BorrowTicket t;
    memset(&t, 0, sizeof t);
    snprintf(t.id, sizeof t.id, "PM%05ld", lib.nextTicketNo++);
    Utils::copyStr(t.cmnd, cmnd, CMND_LEN);
    Utils::copyStr(t.isbn, isbn, ISBN_LEN);
    t.borrowDate = date;
    t.dueDate = date.addDays(lib.config.loanDays[r->cardType]);
    t.status = TICKET_BORROWING;
    t.fine = 0;

    --b->available;                                  // sửa trực tiếp bản ghi trong cây AVL
    lib.tickets.pushBack(t);
    addTransaction(TRANS_BORROW, t, date, 0);
    lib.addHistoryEdges(cmnd, isbn);                 // cạnh loại 1 trong đồ thị sách
    lib.markDirty();
    Logger::log("BORROW", std::string(t.id) + " cmnd=" + cmnd + " isbn=" + isbn);
    if (ticketId) *ticketId = t.id;
    return Result::success(std::string("Lap phieu ") + t.id + ", han tra " + t.dueDate.toString());
}

long BorrowService::calcFine(const BorrowTicket& t, const Date& returnDate) const {
    int late = Date::daysBetween(t.dueDate, returnDate);
    return late > 0 ? late * lib.config.finePerDay : 0;
}

Result BorrowService::returnBook(const std::string& ticketId, const Date& returnDate) {
    BorrowTicket* t = findTicket(ticketId);
    if (!t) return Result::fail("Khong tim thay phieu " + ticketId);
    if (t->status == TICKET_RETURNED) return Result::fail("Phieu " + ticketId + " da tra truoc do");
    if (!returnDate.isValid() || returnDate < t->borrowDate) return Result::fail("Ngay tra phai sau ngay muon");

    t->fine = calcFine(*t, returnDate);
    t->returnDate = returnDate;
    t->status = TICKET_RETURNED;
    Book* b = lib.books.find(t->isbn);
    if (b && b->available < b->quantity) ++b->available;

    addTransaction(TRANS_RETURN, *t, returnDate, 0);
    if (t->fine > 0) addTransaction(TRANS_FINE, *t, returnDate, t->fine);
    lib.markDirty();
    Logger::log("RETURN", std::string(t->id) + " fine=" + std::to_string(t->fine));

    if (t->fine == 0) return Result::success("Tra sach dung han, phieu " + ticketId);
    int late = Date::daysBetween(t->dueDate, returnDate);
    return Result::success("Tra tre " + std::to_string(late) + " ngay, tien phat " + std::to_string(t->fine) + " dong");
}

Result BorrowService::returnByReaderBook(const std::string& cmnd, const std::string& isbn, const Date& returnDate) {
    BorrowTicket* t = lib.tickets.find([&](const BorrowTicket& x) {
        return cmnd == x.cmnd && isbn == x.isbn && x.status != TICKET_RETURNED;
    });
    if (!t) return Result::fail("Doc gia " + cmnd + " khong dang muon sach " + isbn);
    return returnBook(t->id, returnDate);
}

int BorrowService::refreshOverdue(const Date& today) {
    int changed = 0;
    lib.tickets.forEach([&](BorrowTicket& t) {
        if (t.status == TICKET_BORROWING && t.dueDate < today) {
            t.status = TICKET_OVERDUE;
            ++changed;
        }
    });
    if (changed > 0) lib.markDirty();
    return changed;
}

int BorrowService::activeCount(const std::string& cmnd) {
    return lib.tickets.countIf([&](const BorrowTicket& t) { return cmnd == t.cmnd && t.status != TICKET_RETURNED; });
}

BorrowTicket* BorrowService::findTicket(const std::string& ticketId) {
    std::string id = Utils::trim(ticketId);
    return lib.tickets.find([&](const BorrowTicket& t) { return id == t.id; });
}
