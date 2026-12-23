#include "StatisticsService.h"
#include "BookService.h"
#include "ReaderService.h"
#include "BorrowService.h"
#include "Exporter.h"
#include "Config.h"
#include "Logger.h"

#include <cassert>
#include <cstdio>
#include <iostream>

const std::string DIR = "bin/report_data";

std::string readAll(const std::string& path) {
    std::string s;
    FILE* f = fopen(path.c_str(), "r");
    assert(f);
    char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
    fclose(f);
    return s;
}

void testConfigLoadSave() {
    FileStorage::makeDir(DIR);
    std::string path = DIR + "/config.txt";
    assert(Exporter::writeText(path, "# test\nfinePerDay=5000\nmaxBooksStudent=4\nloanDaysNormal=10\nuseColor=0\nkhongbiet=1\nbackupKeep=-3\n").ok);
    Config c;
    assert(c.load(path));
    assert(c.finePerDay == 5000 && c.maxBooks[0] == 4 && c.loanDays[2] == 10 && !c.useColor);
    assert(c.backupKeep == 30);                                     // giá trị sai -> giữ mặc định
    assert(c.save(path));
    Config d;
    assert(d.load(path) && d.finePerDay == 5000 && d.maxBooks[0] == 4 && !d.useColor);
    Config missing;
    assert(!missing.load(DIR + "/khong_co.txt") && missing.finePerDay == 2000);
}

void testReportFiles() {
    Library lib(DIR);
    BookService(lib).addBook(BookService::makeBook("9786040000001", "Lập trình, \"C\"", "A", "CNTT", 2020, 2));
    ReaderService rs(lib);
    rs.addReader(rs.makeReader("079012345678", "Nguyễn Văn An", "an@a.com", "0900000000", 0, Date{1, 1, 2026}));
    BorrowService bs(lib);
    std::string id;
    assert(bs.borrow("079012345678", "9786040000001", Date{1, 3, 2026}, &id).ok);
    assert(bs.returnBook(id, Date{20, 3, 2026}).ok);                // trễ 5 ngày

    StatisticsService st(lib);
    std::string rep = st.buildReport(2026);
    assert(rep.find("NAM 2026") != std::string::npos && rep.find("Nguyễn Văn An") != std::string::npos);
    assert(st.exportReport(2026, DIR + "/r.txt").ok && readAll(DIR + "/r.txt") == rep);
    assert(st.exportReportCsv(2026, DIR + "/r.csv").ok);
    std::string csv = readAll(DIR + "/r.csv");
    assert(csv.find("\"Lập trình, \"\"C\"\"\"") != std::string::npos);   // escape dấu phẩy và ngoặc kép
    assert(csv.find("Tien phat theo thang,3/2026,,10000") != std::string::npos);

    assert(Exporter::exportBooksCsv(lib, DIR + "/b.csv").ok);
    assert(!Exporter::exportBooksTxt(lib, DIR + "/khong/ton/tai.txt").ok);
}

void testImportReportsBadLines() {
    std::string path = DIR + "/readers.txt";
    Exporter::writeText(path,
        "# CMND|Ho ten|Email|SDT|Loai|Ngay\n"
        "079000000001|Doc gia A|a@a.com|0900000001|0|01/01/2026\n"
        "079000000002|Sai email|khong-email|0900000002|0|01/01/2026\n"
        "079000000003|Sai ngay|c@a.com|0900000003|0|31/02/2026\n"
        "079000000004|Thieu truong\n");
    Library lib(DIR);
    Result r = Exporter::importReadersTxt(lib, path);
    assert(r.ok && lib.readers.size() == 1);
    assert(r.message.find("loi 3 dong") != std::string::npos && r.message.find("dong 5") != std::string::npos);
}

int main() {
    Logger::setFile(DIR + "/log.txt");
    testConfigLoadSave();
    testReportFiles();
    testImportReportsBadLines();
    std::cout << "test_report_config: passed" << std::endl;
    return 0;
}
