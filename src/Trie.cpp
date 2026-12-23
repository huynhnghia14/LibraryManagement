#include "Trie.h"
#include "Utils.h"

Trie::Trie() : root(new TrieNode()), nodeCount(1), wordCount(0) {}

Trie::~Trie() {
    destroy(root);
}

void Trie::destroy(TrieNode* n) {
    if (!n) return;
    for (int i = 0; i < ALPHABET; ++i) destroy(n->children[i]);
    delete n;
}

void Trie::clear() {
    destroy(root);
    root = new TrieNode();
    nodeCount = 1;
    wordCount = 0;
}

int Trie::charIndex(char c) {
    if (c >= 'a' && c <= 'z') return c - 'a';
    if (c >= '0' && c <= '9') return 26 + (c - '0');
    if (c == ' ') return 36;
    return -1;
}

char Trie::charOf(int i) {
    if (i < 26) return (char)('a' + i);
    if (i < 36) return (char)('0' + i - 26);
    return ' ';
}

int Trie::lowestBit(unsigned long long mask) {
#if defined(__GNUC__)
    return __builtin_ctzll(mask);
#else
    int i = 0;
    while (!(mask & 1ULL)) {
        mask >>= 1;
        ++i;
    }
    return i;
#endif
}

TrieNode* Trie::walk(const std::string& key) const {
    TrieNode* n = root;
    for (size_t k = 0; k < key.size() && n; ++k) {
        int i = charIndex(key[k]);
        if (i >= 0) n = n->children[i];             // ký tự ngoài bảng chữ cái bị bỏ qua
    }
    return n;
}

void Trie::insert(const std::string& word, int bookIdx) {
    std::string w = Utils::normalize(word);
    if (w.empty()) return;
    if (exists(w)) {                                 // tên đã có: chỉ thêm chỉ số sách nếu chưa có
        TrieNode* end = walk(w);
        for (int k = 0; k < end->bookIdx.size(); ++k) {
            if (end->bookIdx[k] == bookIdx) return;
        }
    }
    TrieNode* n = root;
    ++n->prefixCount;
    for (size_t k = 0; k < w.size(); ++k) {
        int i = charIndex(w[k]);
        if (i < 0) continue;
        if (!n->children[i]) {
            n->children[i] = new TrieNode();
            n->childMask |= 1ULL << i;
            ++nodeCount;
        }
        n = n->children[i];
        ++n->prefixCount;
    }
    if (!n->isEnd) ++wordCount;
    n->isEnd = true;
    n->bookIdx.pushBack(bookIdx);
}

// Trả về true nếu nút n trở nên thừa (không là cuối từ, không có con) để nút cha cắt bỏ
bool Trie::removeRec(TrieNode* n, const std::string& w, size_t depth, int bookIdx, bool& removed) {
    if (depth == w.size()) {
        if (!n->isEnd) return false;
        for (int k = 0; k < n->bookIdx.size(); ++k) {
            if (n->bookIdx[k] == bookIdx) {
                n->bookIdx.removeAt(k);
                removed = true;
                break;
            }
        }
        if (removed && n->bookIdx.empty()) {
            n->isEnd = false;
            --wordCount;
        }
    } else {
        int i = charIndex(w[depth]);
        TrieNode* child = n->children[i];
        if (!child) return false;
        if (removeRec(child, w, depth + 1, bookIdx, removed)) {
            delete child;
            n->children[i] = nullptr;
            n->childMask &= ~(1ULL << i);
            --nodeCount;
        }
    }
    if (removed) --n->prefixCount;
    return n != root && !n->isEnd && n->prefixCount == 0 && n->childMask == 0;
}

bool Trie::remove(const std::string& word, int bookIdx) {
    std::string w = Utils::normalize(word);
    bool removed = false;
    if (!w.empty()) removeRec(root, w, 0, bookIdx, removed);
    return removed;
}

// DFS cây con theo thứ tự bảng chữ cái -> kết quả sắp xếp sẵn
void Trie::collect(TrieNode* n, std::string& cur, DynamicArray<std::string>& out, int limit) const {
    if (out.size() >= limit) return;
    if (n->isEnd) out.pushBack(cur);
    for (unsigned long long m = n->childMask; m && out.size() < limit; m &= m - 1) {   // chỉ duyệt nhánh có thật
        int i = lowestBit(m);
        cur.push_back(charOf(i));
        collect(n->children[i], cur, out, limit);
        cur.erase(cur.size() - 1);
    }
}

void Trie::collectIds(TrieNode* n, DynamicArray<int>& out, int limit) const {
    if (out.size() >= limit) return;
    for (int k = 0; k < n->bookIdx.size() && out.size() < limit; ++k) out.pushBack(n->bookIdx[k]);
    for (unsigned long long m = n->childMask; m && out.size() < limit; m &= m - 1) {
        collectIds(n->children[lowestBit(m)], out, limit);
    }
}

DynamicArray<std::string> Trie::startsWith(const std::string& prefix, int limit) const {
    DynamicArray<std::string> out;
    std::string p = Utils::normalize(prefix);
    TrieNode* n = walk(p);
    if (n) collect(n, p, out, limit);
    return out;
}

DynamicArray<int> Trie::idsWithPrefix(const std::string& prefix, int limit) const {
    DynamicArray<int> out;
    TrieNode* n = walk(Utils::normalize(prefix));
    if (n) collectIds(n, out, limit);
    return out;
}

int Trie::countPrefix(const std::string& prefix) const {
    TrieNode* n = walk(Utils::normalize(prefix));
    return n ? n->prefixCount : 0;
}

bool Trie::exists(const std::string& word) const {
    TrieNode* n = walk(Utils::normalize(word));
    return n && n->isEnd;
}

size_t Trie::memoryBytes() const {
    return (size_t)nodeCount * sizeof(TrieNode);
}
