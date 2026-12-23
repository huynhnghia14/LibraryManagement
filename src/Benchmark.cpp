#include "Benchmark.h"
#include "Trie.h"
#include "BST.h"

#include <chrono>
#include <climits>
#include <cstdio>

namespace {
    typedef std::chrono::high_resolution_clock Clock;

    double msSince(Clock::time_point start) {
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }

    const char* const WORDS[] = {
        "lap", "trinh", "cau", "truc", "du", "lieu", "giai", "thuat", "toan", "roi", "rac", "tich", "dai", "so",
        "van", "hoc", "lich", "su", "viet", "nam", "kinh", "te", "quan", "tri", "mang", "may", "tinh", "he",
        "dieu", "hanh", "co", "ban", "nang", "cao", "nhap", "mon", "ky", "thuat", "phan", "mem", "tieng", "anh",
        "vat", "ly", "hoa", "sinh", "the", "gioi", "con", "nguoi", "tam", "ly", "xa", "hoi", "khoa", "doi"
    };
    const int WORD_COUNT = sizeof(WORDS) / sizeof(WORDS[0]);

    unsigned nextRand(unsigned& state) {
        state = state * 1103515245u + 12345u;
        return (state >> 16) & 0x7FFF;
    }
}

namespace Benchmark {

DynamicArray<std::string> makeTitles(int n, unsigned seed) {
    DynamicArray<std::string> out;
    out.reserve(n);
    unsigned st = seed;
    for (int i = 0; i < n; ++i) {
        int len = 2 + nextRand(st) % 4;
        std::string t;
        for (int k = 0; k < len; ++k) t += (k ? " " : "") + std::string(WORDS[nextRand(st) % WORD_COUNT]);
        t += " " + std::to_string(nextRand(st) % 100);   // tập / số hiệu để tên ít trùng
        out.pushBack(t);
    }
    return out;
}

void printTrieHeader() {
    printf("|         |   Dem so sach co tien to (ms)    |   Liet ke 20 goi y dau (ms)      |          |             |\n");
    printf("|       n |     Trie |      BST |  Tuan tu |     Trie |      BST |  Tuan tu | Nut Trie | Bo nho Trie |\n");
    printf("|---------|----------|----------|----------|----------|----------|----------|----------|-------------|\n");
}

// Hai kịch bản: (1) đếm số sách có tiền tố – Trie đọc prefixCount tại nút cuối O(|p|);
// (2) liệt kê SUGGEST_LIMIT gợi ý đầu tiên như ô autocomplete. Tiền tố lấy từ chính dữ liệu.
void trieVsOthers(const DynamicArray<std::string>& titles, int queries) {
    const int SUGGEST_LIMIT = 20;
    int n = titles.size();
    if (n == 0) return;
    Trie trie;
    BST<std::string, int> bst;
    for (int i = 0; i < n; ++i) {
        trie.insert(titles[i], i);
        bst.insert(titles[i], i);
    }
    DynamicArray<std::string> prefixes;
    for (int k = 0; k < queries; ++k) {
        const std::string& t = titles[(int)((long)k * 7919 % n)];
        std::string p = t.substr(0, 2 + k % 4);
        if (p[p.size() - 1] == ' ') p.erase(p.size() - 1);   // tiền tố không kết thúc bằng khoảng trắng
        prefixes.pushBack(p);
    }

    long cnt[3] = {0, 0, 0}, sug[3] = {0, 0, 0};
    double ms[6];
    Clock::time_point t0 = Clock::now();
    for (int k = 0; k < queries; ++k) cnt[0] += trie.countPrefix(prefixes[k]);
    ms[0] = msSince(t0);

    t0 = Clock::now();
    for (int k = 0; k < queries; ++k) bst.prefixSearch(prefixes[k], [&](const std::string&, int&) { ++cnt[1]; });
    ms[1] = msSince(t0);

    t0 = Clock::now();
    for (int k = 0; k < queries; ++k) {
        const std::string& p = prefixes[k];
        for (int i = 0; i < n; ++i) {
            if (titles[i].compare(0, p.size(), p) == 0) ++cnt[2];
        }
    }
    ms[2] = msSince(t0);

    t0 = Clock::now();
    for (int k = 0; k < queries; ++k) sug[0] += trie.idsWithPrefix(prefixes[k], SUGGEST_LIMIT).size();
    ms[3] = msSince(t0);

    t0 = Clock::now();
    for (int k = 0; k < queries; ++k)
        bst.prefixSearch(prefixes[k], [&](const std::string&, int&) { ++sug[1]; }, SUGGEST_LIMIT);
    ms[4] = msSince(t0);

    t0 = Clock::now();
    for (int k = 0; k < queries; ++k) {
        const std::string& p = prefixes[k];
        int found = 0;
        for (int i = 0; i < n && found < SUGGEST_LIMIT; ++i) {
            if (titles[i].compare(0, p.size(), p) == 0) ++found;
        }
        sug[2] += found;
    }
    ms[5] = msSince(t0);

    printf("| %7d | %8.3f | %8.3f | %8.3f | %8.3f | %8.3f | %8.3f | %8d | %8.1f KB |\n", n, ms[0], ms[1], ms[2],
           ms[3], ms[4], ms[5], trie.nodes(), trie.memoryBytes() / 1024.0);
    if (cnt[0] != cnt[1] || cnt[0] != cnt[2] || sug[0] != sug[1] || sug[0] != sug[2])
        printf("  !! so ket qua khac nhau: dem %ld/%ld/%ld, goi y %ld/%ld/%ld\n", cnt[0], cnt[1], cnt[2], sug[0], sug[1], sug[2]);
}

}
