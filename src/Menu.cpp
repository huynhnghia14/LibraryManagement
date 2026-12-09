#include "Menu.h"
#include "UI.h"
#include "Logger.h"

#include <iostream>

int showMenu(const std::string& title, const char* const items[], int n) {
    UI::printTitle(title);
    for (int i = 0; i < n; ++i) std::cout << "  " << items[i] << '\n';
    std::cout << "  0. Quay lai / Thoat\n";
    return UI::inputInt("Chon [0-" + std::to_string(n) + "]: ", 0, n);
}

Menu::Menu(Library& l) : lib(l), bookSvc(l), readerSvc(l), borrowSvc(l), statsSvc(l), recommendSvc(l) {}

void Menu::commit(const Result& r) {
    UI::printResult(r);
    if (r.ok && lib.dirty && !lib.save()) UI::printMessage("Khong ghi duoc du lieu ra file!", false);
}

void Menu::notImplemented(int week) {
    UI::printMessage("Chuc nang se duoc cai dat o tuan " + std::to_string(week), false);
}

void Menu::run() {
    static const char* const ITEMS[] = {
        "1. Quan ly sach", "2. Quan ly doc gia", "3. Muon - tra sach",
        "4. Thong ke - bao cao", "5. Goi y - tim kiem nang cao", "6. He thong"
    };
    while (true) {
        int c = showMenu("QUAN LY THU VIEN - MENU CHINH", ITEMS, 6);
        if (c <= 0) break;
        switch (c) {
            case 1: bookMenu(); break;
            case 2: readerMenu(); break;
            case 3: borrowMenu(); break;
            case 4: statsMenu(); break;
            case 5: recommendMenu(); break;
            case 6: systemMenu(); break;
        }
    }
    UI::printMessage("Tam biet!", true);
}


