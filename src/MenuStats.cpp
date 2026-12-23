#include "Menu.h"
#include "UI.h"
#include "Utils.h"
#include "Benchmark.h"

#include <chrono>

#include <cstdio>
#include <iostream>

namespace {
    const int BAR_MAX = 40;

    int askYear() {
        int y = Utils::currentYear();
        std::string s = UI::inputOptional("Nam [" + std::to_string(y) + "]: ", 4);
        return Utils::isDigits(s, 4, 4) ? std::stoi(s) : y;
    }
}

// ===================== THỐNG KÊ – BÁO CÁO =====================

void Menu::statsMenu() {
    static const char* const ITEMS[] = {
        "1. Luot muon theo thang", "2. Luot muon theo the loai", "3. Luot muon theo doc gia",
        "4. Top 10 sach", "5. Top 10 doc gia", "6. Xuat bao cao .txt / .csv"
    };
    int c;
    while ((c = showMenu("THONG KE - BAO CAO", ITEMS, 6)) > 0) {
        switch (c) {
            case 1: byMonthUI(); break;
            case 2: byCategoryUI(); break;
            case 3: byReaderUI(false); break;
            case 4: topBooksUI(); break;
            case 5: byReaderUI(true); break;
            case 6: exportReportUI(); break;
        }
    }
}

void Menu::byMonthUI() {
    UI::printTitle("LUOT MUON VA TIEN PHAT THEO THANG");
    int year = askYear();
    int counts[12];
    long fines[12];
    statsSvc.byMonth(year, counts);
    statsSvc.fineByMonth(year, fines);
    int maxCount = 1, total = 0;
    long totalFine = 0;
    for (int m = 0; m < 12; ++m) {
        if (counts[m] > maxCount) maxCount = counts[m];
        total += counts[m];
        totalFine += fines[m];
    }
    for (int m = 0; m < 12; ++m) {
        std::string bar(counts[m] * BAR_MAX / maxCount, '#');
        printf("  Thang %2d | %4d | %-40s | phat %ld\n", m + 1, counts[m], bar.c_str(), fines[m]);
    }
    std::cout << "Tong nam " << year << ": " << total << " luot muon, " << totalFine << " dong tien phat\n";
}

void Menu::byCategoryUI() {
    UI::printTitle("LUOT MUON THEO THE LOAI");
    DynamicArray<CountItem> list = statsSvc.byCategory();
    static const int W[3] = {20, 9, 40};
    static const std::string HEAD[3] = {"The loai", "Luot", ""};
    UI::printLine(W, 3);
    UI::printRow(HEAD, W, 3);
    UI::printLine(W, 3);
    int maxCount = list.empty() ? 1 : list[0].count;
    for (int i = 0; i < list.size(); ++i) {
        std::string row[3] = {list[i].key, std::to_string(list[i].count), std::string(list[i].count * BAR_MAX / maxCount, '#')};
        UI::printRow(row, W, 3);
    }
    UI::printLine(W, 3);
}

void Menu::byReaderUI(bool top10Only) {
    UI::printTitle(top10Only ? "TOP 10 DOC GIA MUON NHIEU NHAT" : "LUOT MUON THEO DOC GIA");
    DynamicArray<CountItem> list = top10Only ? statsSvc.top10Readers() : statsSvc.byReader();
    static const int W[5] = {4, 12, 26, 10, 6};
    static const std::string HEAD[5] = {"#", "CMND", "Ho ten", "Loai the", "Luot"};
    UI::printLine(W, 5);
    UI::printRow(HEAD, W, 5);
    UI::printLine(W, 5);
    for (int i = 0; i < list.size(); ++i) {
        Reader* r = lib.readers.find(list[i].key);
        std::string row[5] = {std::to_string(i + 1), list[i].key, r ? r->name : "(da xoa)",
                              r ? ReaderService::cardTypeName(r->cardType) : "", std::to_string(list[i].count)};
        UI::printRow(row, W, 5);
    }
    UI::printLine(W, 5);
}

void Menu::topBooksUI() {
    UI::printTitle("TOP 10 SACH DUOC MUON NHIEU NHAT");
    DynamicArray<CountItem> list = statsSvc.top10Books();
    static const int W[5] = {4, 13, 34, 14, 6};
    static const std::string HEAD[5] = {"#", "ISBN", "Ten sach", "The loai", "Luot"};
    UI::printLine(W, 5);
    UI::printRow(HEAD, W, 5);
    UI::printLine(W, 5);
    for (int i = 0; i < list.size(); ++i) {
        Book* b = lib.books.find(list[i].key);
        std::string row[5] = {std::to_string(i + 1), list[i].key, b ? b->title : "(da xoa)", b ? b->category : "",
                              std::to_string(list[i].count)};
        UI::printRow(row, W, 5);
    }
    UI::printLine(W, 5);
}

void Menu::exportReportUI() {
    UI::printTitle("XUAT BAO CAO");
    int year = askYear();
    int kind = UI::inputInt("Dinh dang (1 = .txt, 2 = .csv): ", 1, 2);
    if (kind < 1) return;
    FileStorage::makeDir(lib.dir() + "/reports");
    std::string def = lib.dir() + "/reports/baocao_" + std::to_string(year) + (kind == 1 ? ".txt" : ".csv");
    std::string path = UI::inputOptional("Duong dan file [" + def + "]: ", 200);
    if (path.empty()) path = def;
    UI::printResult(kind == 1 ? statsSvc.exportReport(year, path) : statsSvc.exportReportCsv(year, path));
}

// ===================== GỢI Ý – TÌM KIẾM NÂNG CAO =====================

void Menu::recommendMenu() {
    static const char* const ITEMS[] = {
        "1. Goi y cung the loai (BFS)", "2. Lien quan theo lich su muon",
        "3. Autocomplete ten sach (Trie)", "4. Demo & so sanh Trie", "5. Nhom sach lien thong (DFS)"
    };
    int c;
    while ((c = showMenu("GOI Y - TIM KIEM NANG CAO", ITEMS, 5)) > 0) {
        switch (c) {
            case 1: sameCategoryUI(); break;
            case 2: relatedUI(); break;
            case 3: autocompleteUI(); break;
            case 4: trieDemoUI(); break;
            case 5: groupsUI(); break;
        }
    }
}

void Menu::printSuggestions(const DynamicArray<Suggestion>& list, const char* scoreLabel) {
    if (list.empty()) {
        UI::printMessage("Khong co goi y phu hop", false);
        return;
    }
    static const int W[6] = {3, 13, 34, 14, 4, 9};
    const std::string head[6] = {"#", "ISBN", "Ten sach", "The loai", "Con", scoreLabel};
    UI::printLine(W, 6);
    UI::printRow(head, W, 6);
    UI::printLine(W, 6);
    for (int i = 0; i < list.size(); ++i) {
        Book* b = lib.books.find(list[i].isbn);
        if (!b) continue;
        std::string row[6] = {std::to_string(i + 1), b->isbn, b->title, b->category, std::to_string(b->available),
                              std::to_string(list[i].score)};
        UI::printRow(row, W, 6);
    }
    UI::printLine(W, 6);
}

void Menu::sameCategoryUI() {
    UI::printTitle("GOI Y SACH CUNG THE LOAI (BFS tren do thi)");
    std::string isbn = UI::inputString("ISBN sach goc: ", ISBN_LEN);
    Book* b = lib.books.find(isbn);
    if (!b) {
        UI::printMessage("Khong tim thay sach co ISBN " + isbn, false);
        return;
    }
    std::cout << "Sach goc: " << b->title << " [" << b->category << "]\n";
    printSuggestions(recommendSvc.sameCategory(isbn), "Luot muon");
}

void Menu::relatedUI() {
    UI::printTitle("GOI Y THEO LICH SU MUON");
    int how = UI::inputInt("Goi y theo (1 = mot cuon sach, 2 = mot doc gia): ", 1, 2);
    if (how == 1) {
        std::string isbn = UI::inputString("ISBN: ", ISBN_LEN);
        Book* b = lib.books.find(isbn);
        if (!b) {
            UI::printMessage("Khong tim thay sach co ISBN " + isbn, false);
            return;
        }
        std::cout << "Doc gia muon \"" << b->title << "\" cung thuong muon:\n";
        printSuggestions(recommendSvc.byHistoryOfBook(isbn), "Cung muon");
    } else if (how == 2) {
        std::string cmnd = session.role == ROLE_READER ? session.cmnd : UI::inputString("CMND: ", CMND_LEN);
        Reader* r = lib.readers.find(cmnd);
        if (!r) {
            UI::printMessage("Khong tim thay doc gia co CMND " + cmnd, false);
            return;
        }
        std::cout << "Goi y cho " << r->name << " dua tren cac sach da muon:\n";
        printSuggestions(recommendSvc.byHistoryOfReader(cmnd), "Diem");
    }
}

void Menu::groupsUI() {
    UI::printTitle("NHOM SACH LIEN THONG (DFS)");
    int type = UI::inputInt("Loai canh (0 = cung the loai, 1 = cung doc gia muon): ", 0, 1);
    if (type < 0) return;
    DynamicArray<int> group;
    int n = recommendSvc.groups(type, group);
    std::cout << "Do thi: " << lib.bookGraph.vertexCount() << " dinh, " << lib.bookGraph.edgeCount()
              << " canh. So nhom lien thong: " << n << '\n';
    for (int g = 0; g < n; ++g) {
        int size = 0;
        std::string sample;
        for (int u = 0; u < group.size(); ++u) {
            if (group[u] != g) continue;
            Book* b = lib.books.find(lib.bookGraph.label(u));
            if (++size <= 3 && b) sample += (sample.empty() ? "" : "; ") + std::string(b->title);
        }
        if (size > 1 || type == EDGE_SAME_CATEGORY)
            std::cout << "  Nhom " << g + 1 << ": " << size << " sach - " << sample << (size > 3 ? "; ..." : "") << '\n';
    }
    if (type == EDGE_SAME_READER) std::cout << "(An cac sach chua tung duoc muon cung sach khac)\n";
}

// Gõ tiền tố (có dấu hay không dấu đều được), Trie trả về các sách có tên bắt đầu bằng tiền tố đó
void Menu::autocompleteUI() {
    UI::printTitle("TIM SACH THEO TIEN TO TEN (Trie - autocomplete)");
    std::cout << "Nhap tien to ten sach, Enter de ket thuc.\n";
    while (true) {
        std::string prefix = UI::inputOptional("Tien to: ", TITLE_LEN);
        if (prefix.empty()) break;
        std::chrono::high_resolution_clock::time_point t0 = std::chrono::high_resolution_clock::now();
        DynamicArray<int> ids = lib.titleTrie.idsWithPrefix(prefix, 20);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::high_resolution_clock::now() - t0).count();
        if (ids.empty()) {
            UI::printMessage("Khong co sach nao bat dau bang \"" + prefix + "\"", false);
            continue;
        }
        printf("Co %d ket qua (%.3f ms, Trie):\n", ids.size(), ms);
        printBookHeader();
        for (int i = 0; i < ids.size(); ++i) {
            Book* b = lib.books.find(lib.bookGraph.label(ids[i]));
            if (b) printBook(*b);
        }
        printBookFooter();
    }
}

void Menu::trieDemoUI() {
    UI::printTitle("DEMO & SO SANH TRIE VOI BST VA TIM TUAN TU");
    std::cout << "Trie hien tai: " << lib.titleTrie.words() << " ten sach, " << lib.titleTrie.nodes() << " nut, ~"
              << lib.titleTrie.memoryBytes() / 1024 << " KB\n";
    std::cout << "Vi du tien to \"lap\": ";
    DynamicArray<std::string> names = lib.titleTrie.startsWith("lap", 5);
    for (int i = 0; i < names.size(); ++i) std::cout << (i ? ", " : "") << names[i];
    std::cout << "\n\nTong thoi gian 1000 truy van tien to (2-5 ky tu):\n";

    DynamicArray<std::string> current;
    lib.books.inorder([&](const std::string&, Book& b) { current.pushBack(Utils::normalize(b.title)); });
    Benchmark::printTrieHeader();
    Benchmark::trieVsOthers(current, 1000);
    int sizes[] = {1000, 10000, 50000};
    for (int n : sizes) Benchmark::trieVsOthers(Benchmark::makeTitles(n), 1000);
    std::cout << "Dem: Trie O(|p|) doc san bo dem tai nut; BST O(log n + k); tuan tu O(n * |p|).\n"
              << "Goi y: Trie O(|p| + 20 * L) gan nhu khong doi khi n tang; tuan tu phai quet tu dau den khi du 20 ket qua.\n";
}
