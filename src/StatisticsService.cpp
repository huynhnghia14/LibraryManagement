#include "StatisticsService.h"
#include "ReaderService.h"
#include "Exporter.h"
#include "Logger.h"

#include <cstdio>

namespace {
    const int TOP_N = 10;

    void increase(HashTable<std::string, int>& counts, const std::string& key) {
        int* c = counts.find(key);
        if (c) ++*c;
        else counts.insert(key, 1);
    }

    std::string pad(const std::string& s, int width) {
        int w = 0;
        for (size_t i = 0; i < s.size(); ++i) {
            if (((unsigned char)s[i] & 0xC0) != 0x80) ++w;
        }
        return w >= width ? s : s + std::string(width - w, ' ');
    }
}

DynamicArray<CountItem> StatisticsService::sortedDesc(HashTable<std::string, int>& counts, int limit) {
    DynamicArray<CountItem> arr;
    counts.forEach([&](const std::string& k, int& c) {
        CountItem it = {k, c};
        arr.pushBack(it);
    });
    // nhiều lượt hơn đứng trước; bằng nhau thì theo khóa để kết quả ổn định
    arr.sort([](const CountItem& a, const CountItem& b) { return a.count > b.count || (a.count == b.count && a.key < b.key); });
    if (limit > 0) {
        while (arr.size() > limit) arr.removeAt(arr.size() - 1);
    }
    return arr;
}

void StatisticsService::byMonth(int year, int counts[12]) {
    for (int m = 0; m < 12; ++m) counts[m] = 0;
    for (int i = 0; i < lib.history.size(); ++i) {
        const Transaction& tr = lib.history[i];
        if (tr.type == TRANS_BORROW && tr.date.year == year) ++counts[tr.date.month - 1];
    }
}

void StatisticsService::fineByMonth(int year, long totals[12]) {
    for (int m = 0; m < 12; ++m) totals[m] = 0;
    for (int i = 0; i < lib.history.size(); ++i) {
        const Transaction& tr = lib.history[i];
        if (tr.type == TRANS_FINE && tr.date.year == year) totals[tr.date.month - 1] += tr.amount;
    }
}

DynamicArray<CountItem> StatisticsService::byCategory() {
    HashTable<std::string, int> counts(101);
    for (int i = 0; i < lib.history.size(); ++i) {
        const Transaction& tr = lib.history[i];
        if (tr.type != TRANS_BORROW) continue;
        Book* b = lib.books.find(tr.isbn);
        increase(counts, b ? b->category : "(sach da xoa)");
    }
    return sortedDesc(counts, 0);
}

DynamicArray<CountItem> StatisticsService::byReader(int limit) {
    HashTable<std::string, int> counts;
    for (int i = 0; i < lib.history.size(); ++i) {
        if (lib.history[i].type == TRANS_BORROW) increase(counts, lib.history[i].cmnd);
    }
    return sortedDesc(counts, limit);
}

DynamicArray<CountItem> StatisticsService::top10Books() {
    HashTable<std::string, int> counts;
    for (int i = 0; i < lib.history.size(); ++i) {
        if (lib.history[i].type == TRANS_BORROW) increase(counts, lib.history[i].isbn);
    }
    return sortedDesc(counts, TOP_N);
}

DynamicArray<CountItem> StatisticsService::top10Readers() {
    return byReader(TOP_N);
}

int StatisticsService::borrowCountOf(const std::string& isbn) {
    int c = 0;
    for (int i = 0; i < lib.history.size(); ++i) {
        if (lib.history[i].type == TRANS_BORROW && isbn == lib.history[i].isbn) ++c;
    }
    return c;
}

std::string StatisticsService::buildReport(int year) {
    std::string out;
    char line[256];
    Date today = Date::today();
    out += "BAO CAO THONG KE THU VIEN - NAM " + std::to_string(year) + "\n";
    out += "Ngay lap: " + today.toString() + "\n";
    snprintf(line, sizeof line, "Tong: %d dau sach, %d doc gia, %d phieu muon, %d giao dich\n\n",
             lib.books.size(), lib.readers.size(), lib.tickets.size(), lib.history.size());
    out += line;

    int months[12];
    long fines[12];
    byMonth(year, months);
    fineByMonth(year, fines);
    out += "1. LUOT MUON VA TIEN PHAT THEO THANG\n   Thang | Luot muon | Tien phat (dong)\n";
    for (int m = 0; m < 12; ++m) {
        snprintf(line, sizeof line, "   %5d | %9d | %ld\n", m + 1, months[m], fines[m]);
        out += line;
    }

    out += "\n2. LUOT MUON THEO THE LOAI\n";
    DynamicArray<CountItem> cats = byCategory();
    for (int i = 0; i < cats.size(); ++i) out += "   " + pad(cats[i].key, 20) + " " + std::to_string(cats[i].count) + "\n";

    out += "\n3. TOP 10 SACH DUOC MUON NHIEU NHAT\n";
    DynamicArray<CountItem> tb = top10Books();
    for (int i = 0; i < tb.size(); ++i) {
        Book* b = lib.books.find(tb[i].key);
        snprintf(line, sizeof line, "   %2d. %s ", i + 1, tb[i].key.c_str());
        out += line + pad(b ? b->title : "(da xoa)", 40) + " " + std::to_string(tb[i].count) + " luot\n";
    }

    out += "\n4. TOP 10 DOC GIA MUON NHIEU NHAT\n";
    DynamicArray<CountItem> tr = top10Readers();
    for (int i = 0; i < tr.size(); ++i) {
        Reader* r = lib.readers.find(tr[i].key);
        snprintf(line, sizeof line, "   %2d. %-12s ", i + 1, tr[i].key.c_str());
        out += line + pad(r ? r->name : "(da xoa)", 28) + " " + std::to_string(tr[i].count) + " luot\n";
    }
    return out;
}

Result StatisticsService::exportReport(int year, const std::string& path) {
    Result r = Exporter::writeText(path, buildReport(year));
    Logger::log("EXPORT_REPORT", path, r.ok);
    return r;
}

Result StatisticsService::exportReportCsv(int year, const std::string& path) {
    std::string out = "\xEF\xBB\xBF";
    int months[12];
    long fines[12];
    byMonth(year, months);
    fineByMonth(year, fines);
    out += "Muc,Khoa,Ten,Gia tri\n";
    for (int m = 0; m < 12; ++m) {
        out += "Luot muon theo thang," + std::to_string(m + 1) + "/" + std::to_string(year) + ",," + std::to_string(months[m]) + "\n";
        out += "Tien phat theo thang," + std::to_string(m + 1) + "/" + std::to_string(year) + ",," + std::to_string(fines[m]) + "\n";
    }
    DynamicArray<CountItem> cats = byCategory();
    for (int i = 0; i < cats.size(); ++i)
        out += "Theo the loai," + Exporter::csvField(cats[i].key) + ",," + std::to_string(cats[i].count) + "\n";
    DynamicArray<CountItem> tb = top10Books();
    for (int i = 0; i < tb.size(); ++i) {
        Book* b = lib.books.find(tb[i].key);
        out += "Top sach," + tb[i].key + "," + Exporter::csvField(b ? b->title : "") + "," + std::to_string(tb[i].count) + "\n";
    }
    DynamicArray<CountItem> tr = top10Readers();
    for (int i = 0; i < tr.size(); ++i) {
        Reader* r = lib.readers.find(tr[i].key);
        out += "Top doc gia," + tr[i].key + "," + Exporter::csvField(r ? r->name : "") + "," + std::to_string(tr[i].count) + "\n";
    }
    Result r = Exporter::writeText(path, out);
    Logger::log("EXPORT_CSV_REPORT", path, r.ok);
    return r;
}
