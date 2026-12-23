#include "Menu.h"
#include "UI.h"
#include "Utils.h"

#include <iostream>

namespace {
    const int TICKET_COLS = 8;
    const int TICKET_WIDTHS[TICKET_COLS] = {7, 12, 13, 24, 10, 10, 10, 9};

    const char* transName(int type) {
        switch (type) {
            case TRANS_BORROW: return "Muon";
            case TRANS_RETURN: return "Tra";
            case TRANS_FINE:   return "Phat";
            default:           return "?";
        }
    }
}

void Menu::borrowMenu() {
    static const char* const ITEMS[] = {
        "1. Lap phieu muon", "2. Tra sach (tinh phat)", "3. Phieu dang muon",
        "4. Phieu qua han", "5. Lich su giao dich"
    };
    int c;
    while (true) {
        int changed = borrowSvc.refreshOverdue(Date::today());              // FR-L-05
        if (changed > 0) commit(Result::success(std::to_string(changed) + " phieu vua chuyen sang qua han"));
        if ((c = showMenu("MUON - TRA SACH", ITEMS, 5)) <= 0) break;
        bool ownView = c == 3 || c == 5;                                   // độc giả được xem phiếu / lịch sử của mình
        if (!allow(ownView ? ACT_VIEW_OWN_TICKETS : ACT_BORROW_RETURN)) continue;
        switch (c) {
            case 1: borrowUI(); break;
            case 2: returnUI(); break;
            case 3: listActiveUI(false); break;
            case 4: listActiveUI(true); break;
            case 5: historyUI(); break;
        }
    }
}

void Menu::printTicketHeader() {
    static const std::string HEAD[TICKET_COLS] = {"Ma", "CMND", "ISBN", "Ten sach", "Ngay muon", "Han tra", "Ngay tra", "TT"};
    UI::printLine(TICKET_WIDTHS, TICKET_COLS);
    UI::printRow(HEAD, TICKET_WIDTHS, TICKET_COLS);
    UI::printLine(TICKET_WIDTHS, TICKET_COLS);
}

void Menu::printTicket(const BorrowTicket& t) {
    Book* b = lib.books.find(t.isbn);
    std::string cols[TICKET_COLS] = {t.id, t.cmnd, t.isbn, b ? b->title : "(da xoa)", t.borrowDate.toString(),
                                     t.dueDate.toString(), t.status == TICKET_RETURNED ? t.returnDate.toString() : "-",
                                     BorrowService::statusName(t.status)};
    UI::printRow(cols, TICKET_WIDTHS, TICKET_COLS);
}

// Enter = hôm nay; cho phép nhập ngày khác để lập / trả phiếu bổ sung
bool Menu::inputDateOrToday(const std::string& label, Date& out) {
    out = Date::today();
    std::string s = UI::inputOptional(label + " [" + out.toString() + "]: ", 10);
    if (s.empty()) return true;
    if (Date::parse(s, out)) return true;
    UI::printMessage("Ngay khong hop le (dd/mm/yyyy)", false);
    return false;
}

void Menu::borrowUI() {
    UI::printTitle("LAP PHIEU MUON");
    std::string cmnd = UI::inputString("CMND doc gia: ", CMND_LEN);
    Reader* r = readerSvc.findByCmnd(cmnd);
    if (!r) {
        UI::printMessage("Khong tim thay doc gia co CMND " + cmnd, false);
        return;
    }
    std::cout << "Doc gia: " << r->name << " (" << ReaderService::cardTypeName(r->cardType) << ") - dang muon "
              << borrowSvc.activeCount(cmnd) << "/" << lib.config.maxBooks[r->cardType] << " cuon\n";
    std::string isbn = UI::inputString("ISBN sach: ", ISBN_LEN);
    Date date;
    if (isbn.empty() || !inputDateOrToday("Ngay muon", date)) return;

    std::string id;
    Result res = borrowSvc.borrow(cmnd, isbn, date, &id);
    commit(res);
    if (!res.ok) return;
    BorrowTicket* t = borrowSvc.findTicket(id);
    Book* b = lib.books.find(isbn);
    std::cout << "+--------------------------- PHIEU MUON ---------------------------+\n"
              << "  Ma phieu : " << t->id << "      Ngay muon: " << t->borrowDate.toString() << '\n'
              << "  Doc gia  : " << r->cmnd << " - " << r->name << '\n'
              << "  Sach     : " << b->isbn << " - " << b->title << '\n'
              << "  Han tra  : " << t->dueDate.toString() << " (" << lib.config.loanDays[r->cardType] << " ngay)"
              << "   Dang muon: " << borrowSvc.activeCount(cmnd) << "/" << lib.config.maxBooks[r->cardType] << '\n'
              << "+------------------------------------------------------------------+\n";
}

void Menu::returnUI() {
    UI::printTitle("TRA SACH");
    int how = UI::inputInt("Tra theo (1 = ma phieu, 2 = CMND + ISBN): ", 1, 2);
    if (how < 1) return;
    std::string id, cmnd, isbn;
    if (how == 1) {
        id = UI::inputString("Ma phieu (vd PM00001): ", TICKET_ID_LEN);
        if (id.empty()) return;
    } else {
        cmnd = UI::inputString("CMND: ", CMND_LEN);
        isbn = UI::inputString("ISBN: ", ISBN_LEN);
        if (cmnd.empty() || isbn.empty()) return;
    }
    Date date;
    if (!inputDateOrToday("Ngay tra", date)) return;
    commit(how == 1 ? borrowSvc.returnBook(id, date) : borrowSvc.returnByReaderBook(cmnd, isbn, date));
}

void Menu::listActiveUI(bool overdueOnly) {
    UI::printTitle(overdueOnly ? "PHIEU QUA HAN" : "PHIEU DANG MUON");
    bool readerOnly = session.role == ROLE_READER;
    std::string cmnd = readerOnly ? session.cmnd
                     : overdueOnly ? "" : UI::inputOptional("Loc theo CMND (Enter = tat ca): ", CMND_LEN);
    int n = 0;
    long expectedFine = 0;
    Date today = Date::today();
    printTicketHeader();
    auto show = [&](const BorrowTicket& t) {
        printTicket(t);
        ++n;
        expectedFine += borrowSvc.calcFine(t, today);
    };
    if (overdueOnly) borrowSvc.listOverdue(show);
    else borrowSvc.listActive(cmnd, show);
    UI::printLine(TICKET_WIDTHS, TICKET_COLS);
    std::cout << "Tong: " << n << " phieu";
    if (expectedFine > 0) std::cout << " | Tien phat neu tra hom nay: " << expectedFine << " dong";
    std::cout << '\n';
}

void Menu::historyUI() {
    UI::printTitle("LICH SU GIAO DICH (mang dong)");
    bool readerOnly = session.role == ROLE_READER;
    std::string cmnd = readerOnly ? session.cmnd : UI::inputOptional("Loc theo CMND (Enter = bo qua): ", CMND_LEN);
    std::string isbn = UI::inputOptional("Loc theo ISBN (Enter = bo qua): ", ISBN_LEN);
    Date from = {1, 1, 1900}, to = {31, 12, 2100};
    std::string s = UI::inputOptional("Tu ngay (Enter = bo qua): ", 10);
    if (!s.empty() && !Date::parse(s, from)) UI::printMessage("Ngay khong hop le, bo qua", false);
    s = UI::inputOptional("Den ngay (Enter = bo qua): ", 10);
    if (!s.empty() && !Date::parse(s, to)) UI::printMessage("Ngay khong hop le, bo qua", false);

    static const int W[7] = {5, 10, 5, 7, 12, 13, 10};
    static const std::string HEAD[7] = {"#", "Ngay", "Loai", "Phieu", "CMND", "ISBN", "So tien"};
    UI::printLine(W, 7);
    UI::printRow(HEAD, W, 7);
    UI::printLine(W, 7);
    int n = 0;
    long fines = 0;
    borrowSvc.history(cmnd, isbn, from, to, [&](const Transaction& tr) {
        std::string row[7] = {std::to_string(tr.id), tr.date.toString(), transName(tr.type), tr.ticketId, tr.cmnd,
                              tr.isbn, tr.amount ? std::to_string(tr.amount) : ""};
        UI::printRow(row, W, 7);
        ++n;
        fines += tr.amount;
    });
    UI::printLine(W, 7);
    std::cout << "Tong: " << n << " giao dich, tong tien phat " << fines << " dong\n";
}
