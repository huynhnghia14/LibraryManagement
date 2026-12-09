#ifndef RECOMMEND_SERVICE_H
#define RECOMMEND_SERVICE_H

#include <string>
#include "Library.h"
#include "DynamicArray.h"

struct Suggestion {
    std::string isbn;
    int score;                                      // lượt mượn (cùng thể loại) hoặc trọng số cạnh (lịch sử)
};

// Gợi ý – tìm kiếm nâng cao (FR-G) dựa trên đồ thị sách
class RecommendService {
    Library& lib;

    int borrowCount(const std::string& isbn) const;
    static void sortByScore(DynamicArray<Suggestion>& list, int limit);

public:
    explicit RecommendService(Library& l) : lib(l) {}

    // BFS theo cạnh cùng thể loại (độ sâu 2), bỏ sách hết bản, sắp theo lượt mượn giảm dần
    DynamicArray<Suggestion> sameCategory(const std::string& isbn, int limit = 10);
    // Láng giềng theo cạnh "cùng độc giả mượn", sắp theo trọng số giảm dần
    DynamicArray<Suggestion> byHistoryOfBook(const std::string& isbn, int limit = 10);
    // Cộng dồn trọng số từ mọi sách độc giả đã mượn, bỏ sách đã mượn
    DynamicArray<Suggestion> byHistoryOfReader(const std::string& cmnd, int limit = 10);
    // DFS: nhóm sách liên thông theo cạnh type; group[u] = số nhóm của đỉnh u
    int groups(int type, DynamicArray<int>& group);
};

#endif
