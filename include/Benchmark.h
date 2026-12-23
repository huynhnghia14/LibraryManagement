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
}

#endif
