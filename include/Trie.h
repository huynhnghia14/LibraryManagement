#ifndef TRIE_H
#define TRIE_H

#include <string>
#include <cstddef>
#include "DynamicArray.h"

const int ALPHABET = 37;                            // a-z (26) + 0-9 (10) + ' ' (1)

struct TrieNode {
    TrieNode* children[ALPHABET];
    unsigned long long childMask;                   // bit i = 1 nếu children[i] khác nullptr (duyệt nhanh)
    bool isEnd;
    int  prefixCount;                               // số sách có tên đi qua nút này (đếm tiền tố O(|p|))
    DynamicArray<int> bookIdx;                      // chỉ số (đỉnh đồ thị) các sách có đúng tên này

    TrieNode() : childMask(0), isEnd(false), prefixCount(0) {
        for (int i = 0; i < ALPHABET; ++i) children[i] = nullptr;
    }
};

// Cây Trie (cây tiền tố) – tìm sách theo tiền tố tên (CTDL tự tìm hiểu)
// Khóa là tên đã chuẩn hóa (không dấu, chữ thường). Chèn / xóa O(L), tìm tiền tố O(|p| + kết quả).
class Trie {
    TrieNode* root;
    int nodeCount;
    int wordCount;

    static int  charIndex(char c);                  // a-z -> 0..25, 0-9 -> 26..35, ' ' -> 36, khác -> -1
    static char charOf(int i);
    static int  lowestBit(unsigned long long mask);  // chỉ số bit 1 thấp nhất
    TrieNode* walk(const std::string& key) const;   // nút ứng với key, nullptr nếu không có
    void collect(TrieNode* n, std::string& cur, DynamicArray<std::string>& out, int limit) const;
    void collectIds(TrieNode* n, DynamicArray<int>& out, int limit) const;
    bool removeRec(TrieNode* n, const std::string& w, size_t depth, int bookIdx, bool& removed);
    static void destroy(TrieNode* n);

public:
    Trie();
    ~Trie();
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    void insert(const std::string& word, int bookIdx);
    bool remove(const std::string& word, int bookIdx);
    DynamicArray<std::string> startsWith(const std::string& prefix, int limit = 20) const;   // các tên
    DynamicArray<int> idsWithPrefix(const std::string& prefix, int limit = 20) const;        // các sách
    int  countPrefix(const std::string& prefix) const;                                     // O(|p|)
    bool exists(const std::string& word) const;
    void clear();

    int    nodes() const { return nodeCount; }
    int    words() const { return wordCount; }
    size_t memoryBytes() const;                     // ước lượng bộ nhớ các nút (phục vụ so sánh)
};

#endif
