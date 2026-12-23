#include "Benchmark.h"
#include "Trie.h"
#include "BST.h"
#include "AVLTree.h"
#include "HashTable.h"
#include "Reader.h"
#include "Utils.h"

#include <chrono>
#include <climits>
#include <cstdio>
#include <cstring>

namespace {
    typedef std::chrono::high_resolution_clock Clock;

    double msSince(Clock::time_point start) {
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }

    const int REPEAT = 3;

    // Chạy f() REPEAT lần, lấy thời gian nhỏ nhất để giảm nhiễu do hệ điều hành
    template <typename F>
    double bestOf(F f) {
        double best = 1e18;
        for (int r = 0; r < REPEAT; ++r) {
            Clock::time_point t0 = Clock::now();
            f();
            double ms = msSince(t0);
            if (ms < best) best = ms;
        }
        return best;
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

    std::string makeIsbn(long i) {
        char buf[20];
        snprintf(buf, sizeof buf, "978%010ld", i);
        return buf;
    }

    std::string makeCmnd(int i) {
        char buf[16];
        snprintf(buf, sizeof buf, "079%09u", (unsigned)i * 7919u % 1000000000u);
        return buf;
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

    long cnt[3], sug[3];
    double ms[6];
    ms[0] = bestOf([&] {
        cnt[0] = 0;
        for (int k = 0; k < queries; ++k) cnt[0] += trie.countPrefix(prefixes[k]);
    });
    ms[1] = bestOf([&] {
        cnt[1] = 0;
        for (int k = 0; k < queries; ++k) bst.prefixSearch(prefixes[k], [&](const std::string&, int&) { ++cnt[1]; });
    });
    ms[2] = bestOf([&] {
        cnt[2] = 0;
        for (int k = 0; k < queries; ++k) {
            const std::string& p = prefixes[k];
            for (int i = 0; i < n; ++i) {
                if (titles[i].compare(0, p.size(), p) == 0) ++cnt[2];
            }
        }
    });
    ms[3] = bestOf([&] {
        sug[0] = 0;
        for (int k = 0; k < queries; ++k) sug[0] += trie.idsWithPrefix(prefixes[k], SUGGEST_LIMIT).size();
    });
    ms[4] = bestOf([&] {
        sug[1] = 0;
        for (int k = 0; k < queries; ++k)
            bst.prefixSearch(prefixes[k], [&](const std::string&, int&) { ++sug[1]; }, SUGGEST_LIMIT);
    });
    ms[5] = bestOf([&] {
        sug[2] = 0;
        for (int k = 0; k < queries; ++k) {
            const std::string& p = prefixes[k];
            int found = 0;
            for (int i = 0; i < n && found < SUGGEST_LIMIT; ++i) {
                if (titles[i].compare(0, p.size(), p) == 0) ++found;
            }
            sug[2] += found;
        }
    });

    printf("| %7d | %8.3f | %8.3f | %8.3f | %8.3f | %8.3f | %8.3f | %8d | %8.1f KB |\n", n, ms[0], ms[1], ms[2],
           ms[3], ms[4], ms[5], trie.nodes(), trie.memoryBytes() / 1024.0);
    if (cnt[0] != cnt[1] || cnt[0] != cnt[2] || sug[0] != sug[1] || sug[0] != sug[2])
        printf("  !! so ket qua khac nhau: dem %ld/%ld/%ld, goi y %ld/%ld/%ld\n", cnt[0], cnt[1], cnt[2], sug[0], sug[1], sug[2]);
}

void printAvlHeader() {
    printf("|       n | Thu tu nhap | Chen AVL (ms) | Chen BST (ms) | Tim AVL (ms) | Tim BST (ms) | Cao AVL | Cao BST |\n");
    printf("|---------|-------------|---------------|---------------|--------------|--------------|---------|---------|\n");
}

void avlVsBst(int n, int queries, bool sortedInput) {
    DynamicArray<std::string> keys;
    keys.reserve(n);
    for (int i = 0; i < n; ++i) keys.pushBack(makeIsbn(6040000000L + i));
    if (!sortedInput) {                              // xáo trộn Fisher-Yates với seed cố định
        unsigned st = 7;
        for (int i = n - 1; i > 0; --i) {
            int j = (int)(((unsigned long)nextRand(st) << 15 | nextRand(st)) % (unsigned long)(i + 1));
            std::string tmp = keys[i];
            keys[i] = keys[j];
            keys[j] = tmp;
        }
    }
    AVLTree<std::string, int> avl;
    BST<std::string, int> bst;
    Clock::time_point t0 = Clock::now();
    for (int i = 0; i < n; ++i) avl.insert(keys[i], i);
    double insAvl = msSince(t0);
    t0 = Clock::now();
    for (int i = 0; i < n; ++i) bst.insert(keys[i], i);
    double insBst = msSince(t0);

    DynamicArray<std::string> probes;               // tạo khóa trước để chỉ đo thời gian tìm
    for (int k = 0; k < queries; ++k) probes.pushBack(makeIsbn(6040000000L + (long)k * 7919 % n));
    long hitA = 0, hitB = 0;
    double findAvl = bestOf([&] {
        hitA = 0;
        for (int k = 0; k < queries; ++k) hitA += avl.find(probes[k]) != nullptr;
    });
    double findBst = bestOf([&] {
        hitB = 0;
        for (int k = 0; k < queries; ++k) hitB += bst.find(probes[k]) != nullptr;
    });

    printf("| %7d | %-11s | %13.3f | %13.3f | %12.3f | %12.3f | %7d | %7d |\n", n, sortedInput ? "tang dan" : "ngau nhien",
           insAvl, insBst, findAvl, findBst, avl.height(), bst.height());
    if (hitA != hitB) printf("  !! ket qua khac nhau: %ld vs %ld\n", hitA, hitB);
}

void printHashHeader() {
    printf("|       n |      q |  Hash (ms) | Tuan tu (ms) | Nhanh hon | He so tai | Chuoi dai nhat |\n");
    printf("|---------|--------|------------|--------------|-----------|-----------|----------------|\n");
}

void hashVsLinear(int n, int queries) {
    HashTable<std::string, Reader> table;
    Reader* arr = new Reader[n];
    for (int i = 0; i < n; ++i) {
        Reader r;
        memset(&r, 0, sizeof r);
        Utils::copyStr(r.cmnd, makeCmnd(i), CMND_LEN);
        table.insert(r.cmnd, r);
        arr[i] = r;
    }
    DynamicArray<std::string> probes;               // một nửa có trong bảng, một nửa không có
    for (int k = 0; k < queries; ++k) probes.pushBack(makeCmnd(k % 2 == 0 ? k % n : n + k));
    long foundHash = 0, foundLinear = 0;
    double hashMs = bestOf([&] {
        foundHash = 0;
        for (int k = 0; k < queries; ++k) foundHash += table.find(probes[k]) != nullptr;
    });
    double linearMs = bestOf([&] {
        foundLinear = 0;
        for (int k = 0; k < queries; ++k) {
            for (int i = 0; i < n; ++i) {
                if (probes[k] == arr[i].cmnd) {
                    ++foundLinear;
                    break;
                }
            }
        }
    });
    printf("| %7d | %6d | %10.3f | %12.3f | %8.1fx | %9.2f | %14d |\n", n, queries, hashMs, linearMs,
           hashMs > 0 ? linearMs / hashMs : 0.0, table.loadFactor(), table.longestChain());
    if (foundHash != foundLinear) printf("  !! ket qua khac nhau: %ld vs %ld\n", foundHash, foundLinear);
    delete[] arr;
}

void runAll() {
    const int QUERIES = 10000;
    printf("\n1) CAY AVL vs CAY BST - quan ly sach theo ISBN (%d lan tim)\n", QUERIES);
    printAvlHeader();
    int avlSizes[] = {1000, 2000, 5000, 10000, 20000};
    for (int n : avlSizes) {
        avlVsBst(n, QUERIES, true);
        avlVsBst(n, QUERIES, false);
    }

    printf("\n2) BANG BAM vs TIM TUAN TU - tim doc gia theo CMND\n");
    printHashHeader();
    int hashSizes[] = {1000, 5000, 10000, 20000, 50000};
    for (int n : hashSizes) hashVsLinear(n, 2000);

    printf("\n3) CAY TRIE vs BST vs TIM TUAN TU - tim sach theo tien to ten (1000 truy van)\n");
    printTrieHeader();
    int trieSizes[] = {1000, 5000, 10000, 20000, 50000};
    for (int n : trieSizes) trieVsOthers(makeTitles(n), 1000);
}

}
