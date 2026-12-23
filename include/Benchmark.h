#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <string>
#include "DynamicArray.h"

// Đo hiệu năng các CTDL tự cài đặt; in bảng kết quả ra màn hình
namespace Benchmark {
    // Sinh n tên sách giả lập (đã chuẩn hóa, không dấu) – cố định theo seed để đo lặp lại được
    DynamicArray<std::string> makeTitles(int n, unsigned seed = 2026);

    // Trie vs BST.prefixSearch vs duyệt tuần tự: q truy vấn tiền tố trên n tên
    void trieVsOthers(const DynamicArray<std::string>& titles, int queries);
    void printTrieHeader();

    // AVL vs BST: chèn n ISBN theo thứ tự tăng dần (trường hợp xấu của BST) và ngẫu nhiên, rồi q lần tìm
    void avlVsBst(int n, int queries, bool sortedInput);
    void printAvlHeader();

    // Bảng băm vs tìm tuần tự trên mảng: n độc giả, q truy vấn (một nửa có, một nửa không có)
    void hashVsLinear(int n, int queries);
    void printHashHeader();

    void runAll();                                  // in đủ 3 bảng (dùng cho "make bench")
}

#endif
