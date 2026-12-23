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

Menu::Menu(Library& l) : lib(l), bookSvc(l), readerSvc(l), borrowSvc(l), statsSvc(l), recommendSvc(l) {
    session.loggedIn = false;
    session.role = ROLE_READER;
}

bool Menu::allow(Action action) {
    if (Auth::can(session, action)) return true;
    UI::printMessage(std::string("Tai khoan ") + Auth::roleName(session.role) + " khong co quyen thuc hien chuc nang nay", false);
    return false;
}

bool Menu::login() {
    const int MAX_TRIES = 3;
    UI::printTitle("DANG NHAP");
    for (int i = 0; i < MAX_TRIES; ++i) {
        std::string user = UI::inputString("Ten dang nhap: ", USERNAME_LEN);
        if (user.empty()) return false;
        std::string pw = UI::inputPassword("Mat khau: ");
        if (Auth::check(lib, user, pw, session)) {
            UI::printMessage("Xin chao " + session.username + " (" + Auth::roleName(session.role) + ")", true);
            return true;
        }
        UI::printMessage("Sai ten dang nhap hoac mat khau (con " + std::to_string(MAX_TRIES - i - 1) + " lan)", false);
    }
    return false;
}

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
    if (!login()) {
        UI::printMessage("Dang nhap that bai, thoat chuong trinh", false);
        return;
    }
    std::string title = "QUAN LY THU VIEN - MENU CHINH [" + session.username + " - " + Auth::roleName(session.role) + "]";
    while (true) {
        int c = showMenu(title, ITEMS, 6);
        if (c <= 0) break;
        switch (c) {
            case 1: bookMenu(); break;
            case 2: if (allow(ACT_MANAGE_DATA)) readerMenu(); break;
            case 3: borrowMenu(); break;
            case 4: if (allow(ACT_STATISTICS)) statsMenu(); break;
            case 5: if (allow(ACT_SEARCH)) recommendMenu(); break;
            case 6: systemMenu(); break;
        }
    }
    UI::printMessage("Tam biet!", true);
}


