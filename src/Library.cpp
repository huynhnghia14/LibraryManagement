#include "Library.h"
#include "Logger.h"
#include "Utils.h"

#include <cstdio>
#include <cstdlib>

namespace {
    const char* const DAT_FILES[] = {"books.dat", "readers.dat", "tickets.dat", "history.dat", "accounts.dat"};
    const int DAT_COUNT = 5;

    std::string isoDate(const Date& d) {
        char buf[16];
        snprintf(buf, sizeof buf, "%04d-%02d-%02d", d.year, d.month, d.day);
        return buf;
    }
}

Library::Library(const std::string& dir)
    : dataDir(dir), nextTicketNo(1), nextTransId(1), dirty(false) {}

void Library::clearAll() {
    books.clear();
    byTitle.clear();
    titleTrie.clear();
    readers.clear();
    tickets.clear();
    history.clear();
    accounts.clear();
    bookGraph.clear();
    vertexOf.clear();
    byCategory.clear();
}

LoadStatus Library::load(std::string& error) {
    config.load(path("config.txt"));

    DynamicArray<Book> bs;
    DynamicArray<Reader> rs;
    DynamicArray<BorrowTicket> ts;
    DynamicArray<Transaction> hs;
    DynamicArray<Account> as;
    LoadStatus st[DAT_COUNT] = {
        FileStorage::readRecords(path("books.dat"), "LIBB", bs),
        FileStorage::readRecords(path("readers.dat"), "LIBR", rs),
        FileStorage::readRecords(path("tickets.dat"), "LIBT", ts),
        FileStorage::readRecords(path("history.dat"), "LIBH", hs),
        FileStorage::readRecords(path("accounts.dat"), "LIBA", as),
    };
    for (int i = 0; i < DAT_COUNT; ++i) {
        if (st[i] == LOAD_CORRUPT) {
            error = std::string("File ") + DAT_FILES[i] + " bi hong hoac sai dinh dang";
            return LOAD_CORRUPT;
        }
    }
    if (st[0] == LOAD_MISSING && st[1] == LOAD_MISSING) return LOAD_MISSING;   // lần chạy đầu

    clearAll();
    for (int i = 0; i < bs.size(); ++i) books.insert(bs[i].isbn, bs[i]);
    for (int i = 0; i < rs.size(); ++i) readers.insert(rs[i].cmnd, rs[i]);
    for (int i = 0; i < ts.size(); ++i) tickets.pushBack(ts[i]);
    history.swap(hs);
    for (int i = 0; i < as.size(); ++i) accounts.insert(as[i].username, as[i]);
    rebuildIndexes();
    dirty = false;
    return LOAD_OK;
}

void Library::rebuildIndexes() {
    byTitle.clear();
    books.inorder([&](const std::string& isbn, Book& b) { byTitle.insert(Utils::normalize(b.title), isbn); });
    rebuildGraph();
    titleTrie.clear();
    books.inorder([&](const std::string& isbn, Book& b) { titleTrie.insert(b.title, *vertexOf.find(isbn)); });

    nextTicketNo = 1;
    tickets.forEach([&](const BorrowTicket& t) {
        long no = atol(t.id + 2);                    // "PM00031" -> 31
        if (no >= nextTicketNo) nextTicketNo = no + 1;
    });
    nextTransId = 1;
    for (int i = 0; i < history.size(); ++i) {
        if (history[i].id >= nextTransId) nextTransId = history[i].id + 1;
    }
}

bool Library::save() {
    FileStorage::makeDir(dataDir);
    DynamicArray<Book> bs;
    DynamicArray<Reader> rs;
    DynamicArray<BorrowTicket> ts;
    DynamicArray<Account> as;
    bs.reserve(books.size());
    books.inorder([&](const std::string&, Book& b) { bs.pushBack(b); });     // ghi theo thứ tự ISBN
    rs.reserve(readers.size());
    readers.forEach([&](const std::string&, Reader& r) { rs.pushBack(r); });
    ts.reserve(tickets.size());
    tickets.forEach([&](const BorrowTicket& t) { ts.pushBack(t); });
    accounts.forEach([&](const std::string&, Account& a) { as.pushBack(a); });

    bool ok = FileStorage::writeRecords(path("books.dat"), "LIBB", bs.raw(), bs.size()) &&
              FileStorage::writeRecords(path("readers.dat"), "LIBR", rs.raw(), rs.size()) &&
              FileStorage::writeRecords(path("tickets.dat"), "LIBT", ts.raw(), ts.size()) &&
              FileStorage::writeRecords(path("history.dat"), "LIBH", history.raw(), history.size()) &&
              FileStorage::writeRecords(path("accounts.dat"), "LIBA", as.raw(), as.size());
    if (ok) dirty = false;
    else Logger::log("SAVE", "ghi file that bai", false);
    return ok;
}

bool Library::backup(const Date& today) {
    std::string root = path("backup");
    std::string target = root + "/" + isoDate(today);
    if (!FileStorage::makeDir(root) || !FileStorage::makeDir(target)) return false;
    bool ok = true;
    for (int i = 0; i < DAT_COUNT; ++i) {
        std::string src = path(DAT_FILES[i]);
        if (FileStorage::fileExists(src)) ok = FileStorage::copyFile(src, target + "/" + DAT_FILES[i]) && ok;
    }
    // chỉ giữ config.backupKeep bản mới nhất (tên thư mục YYYY-MM-DD sắp tăng dần theo thời gian)
    DynamicArray<std::string> all = FileStorage::listSubdirs(root);
    for (int i = 0; i + config.backupKeep < all.size(); ++i) FileStorage::removeDir(root + "/" + all[i]);
    Logger::log("BACKUP", target, ok);
    return ok;
}

bool Library::restore(const std::string& backupName, std::string& error) {
    std::string src = path("backup") + "/" + backupName;
    if (!FileStorage::fileExists(src + "/books.dat")) {
        error = "Khong tim thay ban sao luu " + backupName;
        return false;
    }
    for (int i = 0; i < DAT_COUNT; ++i) {
        std::string from = src + "/" + DAT_FILES[i];
        if (FileStorage::fileExists(from) && !FileStorage::copyFile(from, path(DAT_FILES[i]))) {
            error = std::string("Khong chep duoc ") + DAT_FILES[i];
            return false;
        }
    }
    bool ok = load(error) == LOAD_OK;
    Logger::log("RESTORE", backupName, ok);
    return ok;
}

DynamicArray<std::string> Library::listBackups() const {
    return FileStorage::listSubdirs(path("backup"));
}

// Thêm đỉnh cho sách và nối cạnh loại 0 với mọi sách cùng thể loại (tra nhanh qua byCategory)
static void addBookVertex(Library& lib, const Book& b) {
    int u = lib.bookGraph.addVertex(b.isbn);
    lib.vertexOf.insert(b.isbn, u);
    std::string cat = Utils::normalize(b.category);
    DynamicArray<int>* same = lib.byCategory.find(cat);
    if (!same) {
        lib.byCategory.insert(cat, DynamicArray<int>());
        same = lib.byCategory.find(cat);
    }
    for (int i = 0; i < same->size(); ++i) lib.bookGraph.addEdge(u, (*same)[i], EDGE_SAME_CATEGORY);
    same->pushBack(u);
}

void Library::indexBook(const Book& b) {
    byTitle.insert(Utils::normalize(b.title), b.isbn);
    addBookVertex(*this, b);
    titleTrie.insert(b.title, *vertexOf.find(b.isbn));
}

void Library::retitleBook(const std::string& isbn, const std::string& oldTitle, const std::string& newTitle) {
    byTitle.remove(Utils::normalize(oldTitle), isbn);
    byTitle.insert(Utils::normalize(newTitle), isbn);
    int* u = vertexOf.find(isbn);
    if (u) {
        titleTrie.remove(oldTitle, *u);
        titleTrie.insert(newTitle, *u);
    }
}

void Library::unindexBook(const Book& b) {
    byTitle.remove(Utils::normalize(b.title), b.isbn);
    int* u = vertexOf.find(b.isbn);
    if (!u) return;
    titleTrie.remove(b.title, *u);
    bookGraph.removeVertex(*u);
    DynamicArray<int>* same = byCategory.find(Utils::normalize(b.category));
    if (same) {
        for (int i = 0; i < same->size(); ++i) {
            if ((*same)[i] == *u) {
                same->removeAt(i);
                break;
            }
        }
    }
    vertexOf.remove(b.isbn);
}

// Dựng lại toàn bộ đồ thị: đỉnh theo thứ tự ISBN, cạnh thể loại, cạnh lịch sử mượn
void Library::rebuildGraph() {
    bookGraph.clear();
    vertexOf.clear();
    byCategory.clear();
    books.inorder([&](const std::string&, Book& b) { addBookVertex(*this, b); });

    // mỗi độc giả: danh sách các sách (khác nhau) đã mượn -> nối từng cặp, trọng số cộng dồn
    HashTable<std::string, DynamicArray<int> > borrowed;
    for (int i = 0; i < history.size(); ++i) {
        const Transaction& tr = history[i];
        int* v = tr.type == TRANS_BORROW ? vertexOf.find(tr.isbn) : nullptr;
        if (!v) continue;
        DynamicArray<int>* list = borrowed.find(tr.cmnd);
        if (!list) {
            borrowed.insert(tr.cmnd, DynamicArray<int>());
            list = borrowed.find(tr.cmnd);
        }
        bool seen = false;
        for (int k = 0; k < list->size() && !seen; ++k) seen = (*list)[k] == *v;
        if (seen) continue;
        for (int k = 0; k < list->size(); ++k) bookGraph.addEdge(*v, (*list)[k], EDGE_SAME_READER);
        list->pushBack(*v);
    }
}

void Library::addHistoryEdges(const std::string& cmnd, const std::string& isbn) {
    int* v = vertexOf.find(isbn);
    if (!v) return;
    DynamicArray<int> others;
    int sameBook = 0;
    for (int i = 0; i < history.size(); ++i) {
        const Transaction& tr = history[i];
        if (tr.type != TRANS_BORROW || cmnd != tr.cmnd) continue;
        if (isbn == tr.isbn) {
            ++sameBook;
            continue;
        }
        int* u = vertexOf.find(tr.isbn);
        if (!u) continue;
        bool seen = false;
        for (int k = 0; k < others.size() && !seen; ++k) seen = others[k] == *u;
        if (!seen) others.pushBack(*u);
    }
    if (sameBook > 1) return;                        // đã mượn cuốn này trước đây -> cạnh đã được tính
    for (int k = 0; k < others.size(); ++k) bookGraph.addEdge(*v, others[k], EDGE_SAME_READER);
}
