// Kiểm thử tích hợp: nạp dữ liệu mẫu thật -> mượn / trả -> lưu -> nạp lại -> kiểm tra tính nhất quán
#include "Library.h"
#include "Exporter.h"
#include "BookService.h"
#include "BorrowService.h"
#include "StatisticsService.h"
#include "RecommendService.h"
#include "Auth.h"
#include "Logger.h"

#include <cassert>
#include <cstdio>
#include <iostream>

const std::string DIR = "bin/integration_data";

void cleanDir() {
    FileStorage::makeDir(DIR);
    const char* files[] = {"books.dat", "readers.dat", "tickets.dat", "history.dat", "accounts.dat", "log.txt"};
    for (const char* f : files) std::remove((DIR + "/" + f).c_str());
}

// Bất biến: với mọi sách, số bản còn = tổng - số phiếu chưa trả của sách đó
void checkConsistency(Library& lib) {
    lib.books.inorder([&](const std::string& isbn, Book& b) {
        int active = lib.tickets.countIf([&](const BorrowTicket& t) { return isbn == t.isbn && t.status != TICKET_RETURNED; });
        assert(b.available == b.quantity - active);
    });
    assert(lib.books.isBalanced());
    assert(lib.byTitle.size() == lib.books.size());
    assert(lib.titleTrie.countPrefix("") == lib.books.size());
    int borrows = 0;
    for (int i = 0; i < lib.history.size(); ++i) borrows += lib.history[i].type == TRANS_BORROW;
    assert(borrows == lib.tickets.size());
}

void testSampleDataMeetsRequirement() {
    cleanDir();
    Library lib(DIR);
    assert(Exporter::importBooksTxt(lib, "data/sample/books.txt").ok);
    assert(Exporter::importReadersTxt(lib, "data/sample/readers.txt").ok);
    assert(Exporter::importTicketsTxt(lib, "data/sample/tickets.txt").ok);
    assert(lib.books.size() >= 50 && lib.readers.size() >= 20 && lib.tickets.size() >= 30);   // yêu cầu đề bài
    checkConsistency(lib);
    Auth::ensureDefaultAccounts(lib);
    assert(lib.save());
}

void testFullFlowSurvivesReload() {
    Library lib(DIR);
    std::string err;
    assert(lib.load(err) == LOAD_OK);
    checkConsistency(lib);

    BorrowService borrow(lib);
    std::string cmnd, isbn;
    lib.readers.forEach([&](const std::string& k, Reader& r) {
        if (cmnd.empty() && r.cardType == CARD_LECTURER && borrow.activeCount(k) == 0) cmnd = k;
    });
    lib.books.inorder([&](const std::string& k, Book& b) {
        if (isbn.empty() && b.available > 0) isbn = k;
    });
    int before = lib.books.find(isbn)->available;
    Date day = {3, 11, 2026};
    std::string id;
    assert(borrow.borrow(cmnd, isbn, day, &id).ok);
    assert(lib.books.find(isbn)->available == before - 1);
    assert(StatisticsService(lib).borrowCountOf(isbn) >= 1);
    assert(RecommendService(lib).byHistoryOfReader(cmnd).size() >= 0);
    assert(lib.save());

    Library again(DIR);
    assert(again.load(err) == LOAD_OK);
    checkConsistency(again);
    assert(BorrowService(again).findTicket(id) != nullptr);
    Date later = {20, 12, 2026};                                    // giảng viên hạn 30 ngày -> trễ 17 ngày
    Result r = BorrowService(again).returnBook(id, later);
    assert(r.ok && BorrowService(again).findTicket(id)->fine == 17 * again.config.finePerDay);
    assert(again.books.find(isbn)->available == before);
    Session s = {};
    assert(Auth::check(again, "admin", "admin123", s));
    checkConsistency(again);
}

int main() {
    Logger::setFile(DIR + "/log.txt");
    testSampleDataMeetsRequirement();
    testFullFlowSurvivesReload();
    std::cout << "test_integration: passed" << std::endl;
    return 0;
}
