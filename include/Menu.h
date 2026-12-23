#ifndef MENU_H
#define MENU_H

#include <string>
#include "Library.h"
#include "BookService.h"
#include "ReaderService.h"
#include "BorrowService.h"
#include "StatisticsService.h"
#include "RecommendService.h"
#include "Auth.h"

// Menu chính và các menu con; mỗi mục: nhập -> gọi Service -> hiển thị Result
class Menu {
    Library&      lib;
    BookService   bookSvc;
    ReaderService readerSvc;
    BorrowService borrowSvc;
    StatisticsService statsSvc;
    RecommendService  recommendSvc;
    Session           session;

    // Quản lý sách (MenuBook.cpp)
    void bookMenu();
    bool inputBook(Book& b, const Book* old);
    void addBookUI();
    void editBookUI();
    void removeBookUI();
    void findBookUI();
    void listBooksUI(bool byTitle);
    void importBooksUI();
    void exportBooksUI();
    void printBookHeader();
    void printBook(const Book& b);
    void printBookFooter();

    // Quản lý độc giả (MenuReader.cpp)
    void readerMenu();
    bool inputReaderInfo(Reader& r, const Reader* old);
    void addReaderUI();
    void editReaderUI();
    void removeReaderUI();
    void findReaderUI();
    void listReadersUI();
    void readerStatsUI();
    void printReaderHeader();
    void printReader(const Reader& r);

    // Mượn – trả sách (MenuBorrow.cpp)
    void borrowMenu();
    bool inputDateOrToday(const std::string& label, Date& out);
    void borrowUI();
    void returnUI();
    void listActiveUI(bool overdueOnly);
    void historyUI();
    void printTicketHeader();
    void printTicket(const BorrowTicket& t);

    // Thống kê và gợi ý (MenuStats.cpp)
    void statsMenu();
    void byMonthUI();
    void byCategoryUI();
    void byReaderUI(bool top10Only);
    void topBooksUI();
    void exportReportUI();
    void recommendMenu();
    void sameCategoryUI();
    void relatedUI();
    void groupsUI();
    void autocompleteUI();                // Trie (dùng chung cho menu sách 1.7 và gợi ý 5.3)
    void trieDemoUI();
    void printSuggestions(const DynamicArray<Suggestion>& list, const char* scoreLabel);

    // Hệ thống (MenuSystem.cpp)
    void systemMenu();
    void backupUI();
    void restoreUI();
    void viewLogUI();
    void accountsUI();
    void changePasswordUI();
    void toggleColorUI();

    bool login();
    bool allow(Action action);      // kiểm tra quyền, báo lỗi nếu không được phép

    void commit(const Result& r);   // in kết quả, lưu file ngay nếu dữ liệu thay đổi
    void notImplemented(int week);

public:
    explicit Menu(Library& l);
    void run();
};

// In menu và trả về lựa chọn (0..n); giá trị < 0 nếu hết input
int showMenu(const std::string& title, const char* const items[], int n);

#endif
