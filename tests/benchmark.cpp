// Đo hiệu năng các CTDL: chạy bằng "make bench"
#include "Benchmark.h"

#include <cstdio>

int main() {
    printf("BANG SO SANH HIEU NANG CAC CAU TRUC DU LIEU (ms, -O2, lay thoi gian nho nhat cua 3 lan chay)\n");
    Benchmark::runAll();
    return 0;
}
