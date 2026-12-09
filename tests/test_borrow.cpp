#include "BorrowService.h"
#include "BookService.h"
#include "ReaderService.h"
#include "Logger.h"

#include <cassert>
#include <iostream>
#include <string>

const std::string SV = "079012345678", GV = "079087654321";
const std::string B1 = "9786040000001", B2 = "9786040000002", B3 = "9786040000003", B4 = "9786040000004";
const Date REG = {1, 9, 2026}, D1 = {1, 10, 2026};

void setup(Library& lib) {
    BookService bs(lib);
    ReaderService rs(lib);
    bs.addBook(BookService::makeBook(B1, "Giai tich", "A", "Toan", 2020, 2));
    bs.addBook(BookService::makeBook(B2, "Dai so", "B", "Toan", 2020, 1));
    bs.addBook(BookService::makeBook(B3, "Lap trinh C", "C", "CNTT", 2020, 3));
    bs.addBook(BookService::makeBook(B4, "Giai thuat", "D", "CNTT", 2020, 3));
    rs.addReader(rs.makeReader(SV, "Sinh vien", "sv@a.com", "0900000001", CARD_STUDENT, REG));    // tối đa 3, 14 ngày
    rs.addReader(rs.makeReader(GV, "Giang vien", "gv@a.com", "0900000002", CARD_LECTURER, REG));  // tối đa 5, 30 ngày
}

void testBorrowCreatesTicketAndHistory() {
    Library lib;
    setup(lib);
    BorrowService svc(lib);
    std::string id;
    assert(svc.borrow(SV, B1, D1, &id).ok && id == "PM00001");
    BorrowTicket* t = svc.findTicket(id);
    assert(t->dueDate.day == 15 && t->dueDate.month == 10);               // sinh viên mượn 14 ngày
    assert(lib.books.find(B1)->available == 1);
    assert(lib.history.size() == 1 && lib.history[0].type == TRANS_BORROW);
}

void testConstraints() {
    Library lib;
    setup(lib);
    BorrowService svc(lib);
    assert(!svc.borrow("000000000", B1, D1).ok);                           // (a) không có độc giả
    lib.readers.find(GV)->status = READER_LOCKED;
    assert(!svc.borrow(GV, B1, D1).ok);                                    // (b) thẻ khóa
    lib.readers.find(GV)->status = READER_ACTIVE;
    Date afterExpiry = {2, 9, 2027};
    assert(!svc.borrow(GV, B1, afterExpiry).ok);                           // (b) thẻ hết hạn
    assert(!svc.borrow(SV, "9786049999999", D1).ok);                       // (e) không có sách
    assert(svc.borrow(SV, B2, D1).ok);
    assert(!svc.borrow(GV, B2, D1).ok);                                    // (e) sách hết
    assert(!svc.borrow(SV, B2, D1).ok);                                    // (f) mượn trùng
    assert(svc.borrow(SV, B1, D1).ok && svc.borrow(SV, B3, D1).ok);
    assert(!svc.borrow(SV, B4, D1).ok);                                    // (d) đủ 3 cuốn
    assert(svc.activeCount(SV) == 3);
}

void testOverdueBlocksBorrowing() {
    Library lib;
    setup(lib);
    BorrowService svc(lib);
    svc.borrow(SV, B1, D1);
    Date late = {20, 10, 2026};                                            // hạn trả 15/10
    assert(!svc.checkConstraints(SV, B3, late).ok);                        // (c) có phiếu quá hạn
    assert(svc.refreshOverdue(late) == 1);
    assert(svc.findTicket("PM00001")->status == TICKET_OVERDUE);
    assert(svc.refreshOverdue(late) == 0);
}

void testReturnAndFine() {
    Library lib;
    setup(lib);
    BorrowService svc(lib);
    svc.borrow(SV, B1, D1);
    assert(svc.calcFine(*svc.findTicket("PM00001"), Date{15, 10, 2026}) == 0);
    Date ret = {18, 10, 2026};                                             // trễ 3 ngày x 2000
    Result r = svc.returnBook("PM00001", ret);
    assert(r.ok);
    BorrowTicket* t = svc.findTicket("PM00001");
    assert(t->status == TICKET_RETURNED && t->fine == 6000);
    assert(lib.books.find(B1)->available == 2);
    assert(lib.history.size() == 3 && lib.history[2].type == TRANS_FINE && lib.history[2].amount == 6000);
    assert(!svc.returnBook("PM00001", ret).ok);                            // trả lần 2
    assert(!svc.returnBook("PM99999", ret).ok);
}

void testReturnByReaderBookAndDates() {
    Library lib;
    setup(lib);
    BorrowService svc(lib);
    svc.borrow(GV, B3, D1);
    Date before = {30, 9, 2026};
    assert(!svc.returnByReaderBook(GV, B3, before).ok);                    // ngày trả trước ngày mượn
    assert(svc.returnByReaderBook(GV, B3, D1).ok);
    assert(!svc.returnByReaderBook(GV, B3, D1).ok);
}

void testCannotRemoveReaderOrBookWhileBorrowing() {
    Library lib;
    setup(lib);
    BorrowService svc(lib);
    svc.borrow(SV, B1, D1);
    assert(!ReaderService(lib).removeReader(SV).ok);
    assert(!BookService(lib).removeBook(B1).ok);
    svc.returnBook("PM00001", D1);
    assert(ReaderService(lib).removeReader(SV).ok);
}

int main() {
    Logger::setFile("bin/test_borrow.log");
    testBorrowCreatesTicketAndHistory();
    testConstraints();
    testOverdueBlocksBorrowing();
    testReturnAndFine();
    testReturnByReaderBookAndDates();
    testCannotRemoveReaderOrBookWhileBorrowing();
    std::cout << "test_borrow: passed" << std::endl;
    return 0;
}
