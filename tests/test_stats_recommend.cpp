#include "StatisticsService.h"
#include "RecommendService.h"
#include "BorrowService.h"
#include "BookService.h"
#include "ReaderService.h"
#include "Logger.h"

#include <cassert>
#include <iostream>

const Date REG = {1, 1, 2026};

// 3 sách CNTT (C1..C3), 2 sách Toán (T1, T2); độc giả R1 mượn C1, T1; R2 mượn C1, T1, C2; R3 mượn C1
void setup(Library& lib) {
    BookService bs(lib);
    ReaderService rs(lib);
    const char* cntt[] = {"9786040000011", "9786040000012", "9786040000013"};
    const char* toan[] = {"9786040000021", "9786040000022"};
    for (int i = 0; i < 3; ++i) bs.addBook(BookService::makeBook(cntt[i], "CNTT " + std::to_string(i), "A", "CNTT", 2020, 5));
    for (int i = 0; i < 2; ++i) bs.addBook(BookService::makeBook(toan[i], "Toan " + std::to_string(i), "B", "Toán học", 2020, 5));
    const char* readers[] = {"100000001", "100000002", "100000003"};
    for (int i = 0; i < 3; ++i) rs.addReader(rs.makeReader(readers[i], "R", "r@a.com", "0900000000", CARD_LECTURER, REG));

    BorrowService b(lib);
    Date d1 = {5, 3, 2026}, d2 = {10, 4, 2026};
    assert(b.borrow("100000001", cntt[0], d1).ok && b.borrow("100000001", toan[0], d1).ok);
    assert(b.borrow("100000002", cntt[0], d2).ok && b.borrow("100000002", toan[0], d2).ok);
    assert(b.borrow("100000002", cntt[1], d2).ok);
    assert(b.borrow("100000003", cntt[0], d2).ok);
    assert(b.returnBook("PM00001", Date{30, 4, 2026}).ok);       // GV hạn 30 ngày: 04/04 -> trễ 26 ngày
}

void testCounts() {
    Library lib;
    setup(lib);
    StatisticsService st(lib);
    int months[12];
    st.byMonth(2026, months);
    assert(months[2] == 2 && months[3] == 4 && months[0] == 0);
    long fines[12];
    st.fineByMonth(2026, fines);
    assert(fines[3] == 26 * 2000);

    DynamicArray<CountItem> top = st.top10Books();
    assert(top[0].key == "9786040000011" && top[0].count == 3);
    assert(top[1].key == "9786040000021" && top[1].count == 2);
    DynamicArray<CountItem> readers = st.top10Readers();
    assert(readers[0].key == "100000002" && readers[0].count == 3);
    DynamicArray<CountItem> cats = st.byCategory();
    assert(cats[0].key == "CNTT" && cats[0].count == 4 && cats[1].count == 2);
}

void testRecommendations() {
    Library lib;
    setup(lib);
    RecommendService rec(lib);
    DynamicArray<Suggestion> same = rec.sameCategory("9786040000011");
    assert(same.size() == 2);                                      // C2, C3 (không gồm sách Toán)
    assert(same[0].isbn == "9786040000012");                       // C2 được mượn nhiều hơn C3

    DynamicArray<Suggestion> related = rec.byHistoryOfBook("9786040000011");
    assert(related[0].isbn == "9786040000021" && related[0].score == 2);   // R1, R2 cùng mượn C1 + T1

    DynamicArray<Suggestion> forR1 = rec.byHistoryOfReader("100000001");
    assert(forR1.size() == 1 && forR1[0].isbn == "9786040000012");  // C2: R2 mượn cùng C1 và T1

    DynamicArray<int> group;
    assert(rec.groups(EDGE_SAME_CATEGORY, group) == 2);
}

void testRemovedBookLeavesGraph() {
    Library lib;
    setup(lib);
    assert(BookService(lib).removeBook("9786040000013").ok);
    assert(RecommendService(lib).sameCategory("9786040000011").size() == 1);
    lib.rebuildIndexes();                                           // dựng lại từ đầu vẫn nhất quán
    assert(RecommendService(lib).byHistoryOfBook("9786040000011")[0].score == 2);
}

int main() {
    Logger::setFile("bin/test_stats.log");
    testCounts();
    testRecommendations();
    testRemovedBookLeavesGraph();
    std::cout << "test_stats_recommend: passed" << std::endl;
    return 0;
}
