#ifndef LIBRARY_H
#define LIBRARY_H

#include <string>
#include "Book.h"
#include "Reader.h"
#include "BorrowTicket.h"
#include "Transaction.h"
#include "Account.h"
#include "Config.h"
#include "AVLTree.h"
#include "BST.h"
#include "HashTable.h"
#include "LinkedList.h"
#include "DynamicArray.h"
#include "FileStorage.h"
#include "Graph.h"
#include "Trie.h"

// Gom toàn bộ CTDL của chương trình (facade) và việc nạp / lưu / sao lưu dữ liệu.
// Logic nghiệp vụ nằm trong các Service.
class Library {
    std::string dataDir;

    std::string path(const std::string& name) const { return dataDir + "/" + name; }
    void clearAll();

public:
    AVLTree<std::string, Book>        books;        // ISBN -> sách (nguồn dữ liệu chính)
    BST<std::string, std::string>     byTitle;      // tên chuẩn hóa -> ISBN (in danh mục theo tên)
    Trie                              titleTrie;    // tên chuẩn hóa -> đỉnh sách (autocomplete)
    HashTable<std::string, Reader>    readers;      // CMND -> độc giả
    LinkedList<BorrowTicket>          tickets;      // mọi phiếu mượn theo thứ tự lập
    DynamicArray<Transaction>         history;      // lịch sử giao dịch (chỉ thêm vào cuối)
    Graph                             bookGraph;    // đỉnh = sách; cạnh cùng thể loại / cùng độc giả mượn
    HashTable<std::string, int>       vertexOf;     // ISBN -> đỉnh trong bookGraph
    HashTable<std::string, DynamicArray<int> > byCategory;   // thể loại (chuẩn hóa) -> các đỉnh
    HashTable<std::string, Account>   accounts;     // username -> tài khoản đăng nhập
    Config                            config;

    long nextTicketNo;
    long nextTransId;
    bool dirty;

    explicit Library(const std::string& dir = "data");

    const std::string& dir() const { return dataDir; }

    LoadStatus load(std::string& error);            // đọc data/*.dat khi khởi động
    bool save();                                    // ghi lại toàn bộ khi có thay đổi / khi thoát
    bool backup(const Date& today);                 // data/backup/YYYY-MM-DD/
    bool restore(const std::string& backupName, std::string& error);
    DynamicArray<std::string> listBackups() const;
    void rebuildIndexes();                          // dựng lại BST, đồ thị và bộ đếm mã sau khi nạp

    // Cập nhật các chỉ mục phụ khi thêm / xóa / sửa sách (gọi từ BookService)
    void indexBook(const Book& b);
    void unindexBook(const Book& b);
    void retitleBook(const std::string& isbn, const std::string& oldTitle, const std::string& newTitle);
    void rebuildGraph();
    void addHistoryEdges(const std::string& cmnd, const std::string& isbn);   // sau mỗi lần mượn
    void markDirty() { dirty = true; }
};

#endif
