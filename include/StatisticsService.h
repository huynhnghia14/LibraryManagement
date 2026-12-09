#ifndef STATISTICS_SERVICE_H
#define STATISTICS_SERVICE_H

#include <string>
#include "Library.h"
#include "DynamicArray.h"
#include "Result.h"

struct CountItem {
    std::string key;                                // ISBN / CMND / thể loại
    int count;
};

// Thống kê – báo cáo (FR-S): đếm lượt mượn trong lịch sử giao dịch bằng bảng băm tạm,
// sắp giảm dần bằng merge sort của DynamicArray
class StatisticsService {
    Library& lib;

    static DynamicArray<CountItem> sortedDesc(HashTable<std::string, int>& counts, int limit);

public:
    explicit StatisticsService(Library& l) : lib(l) {}

    void byMonth(int year, int counts[12]);
    void fineByMonth(int year, long totals[12]);
    DynamicArray<CountItem> byCategory();
    DynamicArray<CountItem> byReader(int limit = 0);  // limit = 0: tất cả
    DynamicArray<CountItem> top10Books();
    DynamicArray<CountItem> top10Readers();
    int borrowCountOf(const std::string& isbn);

    std::string buildReport(int year);              // báo cáo văn bản tổng hợp
    Result exportReport(int year, const std::string& path);
    Result exportReportCsv(int year, const std::string& path);
};

#endif
