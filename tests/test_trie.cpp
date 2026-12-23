#include "Trie.h"
#include "Library.h"
#include "BookService.h"
#include "Benchmark.h"
#include "Utils.h"

#include <cassert>
#include <climits>
#include <iostream>

void testInsertAndPrefix() {
    Trie t;
    t.insert("Lập trình C++ căn bản", 0);
    t.insert("Lập trình Java", 1);
    t.insert("Lịch sử Việt Nam", 2);
    t.insert("Giải tích 1", 3);
    assert(t.words() == 4);
    DynamicArray<std::string> r = t.startsWith("lap");
    assert(r.size() == 2 && r[0] == "lap trinh c can ban" && r[1] == "lap trinh java");   // thứ tự chữ cái
    assert(t.startsWith("LẬP TRÌNH").size() == 2);         // có dấu / chữ hoa vẫn tìm được
    assert(t.startsWith("l").size() == 3);
    assert(t.startsWith("x").empty());
    assert(t.countPrefix("lap") == 2 && t.countPrefix("") == 4 && t.countPrefix("zz") == 0);
    assert(t.exists("giai tich 1") && !t.exists("giai tich"));
}

void testSameTitleManyBooks() {
    Trie t;
    t.insert("Giải tích", 5);
    t.insert("giai tich", 7);                                // cùng tên chuẩn hóa, sách khác
    t.insert("giai tich", 7);                                // trùng hoàn toàn -> bỏ qua
    DynamicArray<int> ids = t.idsWithPrefix("giai", INT_MAX);
    assert(ids.size() == 2 && t.words() == 1 && t.countPrefix("g") == 2);
}

void testRemovePrunesNodes() {
    Trie t;
    int base = t.nodes();
    t.insert("abc", 1);
    t.insert("abd", 2);
    assert(t.nodes() == base + 4);                           // a, b, c, d
    assert(t.remove("abc", 1));
    assert(!t.remove("abc", 1));
    assert(t.nodes() == base + 3 && t.countPrefix("ab") == 1);
    assert(t.remove("abd", 2));
    assert(t.nodes() == base && t.words() == 0 && t.startsWith("a").empty());
}

void testLimit() {
    Trie t;
    for (int i = 0; i < 100; ++i) t.insert("sach " + std::to_string(i), i);
    assert(t.startsWith("sach", 20).size() == 20);
    assert(t.idsWithPrefix("sach 1", 5).size() == 5);
    assert(t.countPrefix("sach 1") == 11);                   // 1, 10..19
}

void testLibraryKeepsTrieInSync() {
    Library lib;
    BookService svc(lib);
    svc.addBook(BookService::makeBook("9786040000001", "Lập trình C", "A", "CNTT", 2020, 1));
    svc.addBook(BookService::makeBook("9786040000002", "Lập trình Java", "B", "CNTT", 2020, 1));
    assert(lib.titleTrie.countPrefix("lap trinh") == 2);
    Book upd = *svc.findByIsbn("9786040000002");
    Utils::copyStr(upd.title, "Kotlin cơ bản", TITLE_LEN);
    assert(svc.editBook("9786040000002", upd).ok);
    assert(lib.titleTrie.countPrefix("lap trinh") == 1 && lib.titleTrie.exists("kotlin co ban"));
    assert(svc.removeBook("9786040000001").ok);
    assert(lib.titleTrie.countPrefix("lap") == 0);
    DynamicArray<int> ids = lib.titleTrie.idsWithPrefix("kot");
    assert(ids.size() == 1 && lib.bookGraph.label(ids[0]) == "9786040000002");
}

void testTrieMatchesLinearSearch() {
    DynamicArray<std::string> titles = Benchmark::makeTitles(2000);
    Trie t;
    for (int i = 0; i < titles.size(); ++i) t.insert(titles[i], i);
    const char* prefixes[] = {"lap", "giai t", "van hoc", "k", "zz"};
    for (const char* p : prefixes) {
        int linear = 0;
        for (int i = 0; i < titles.size(); ++i) linear += titles[i].compare(0, std::string(p).size(), p) == 0;
        assert(t.countPrefix(p) == linear);
        assert(t.idsWithPrefix(p, INT_MAX).size() == linear);
    }
}

int main() {
    testInsertAndPrefix();
    testSameTitleManyBooks();
    testRemovePrunesNodes();
    testLimit();
    testLibraryKeepsTrieInSync();
    testTrieMatchesLinearSearch();
    std::cout << "test_trie: passed" << std::endl;
    return 0;
}
