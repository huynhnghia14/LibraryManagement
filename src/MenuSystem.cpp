#include "Menu.h"
#include "UI.h"
#include "Logger.h"
#include "Utils.h"

#include <cstdio>
#include <iostream>

namespace {
    const int LOG_LINES_SHOWN = 20;
}

void Menu::systemMenu() {
    static const char* const ITEMS[] = {
        "1. Sao luu du lieu", "2. Phuc hoi tu sao luu", "3. Quan ly tai khoan (Admin)",
        "4. Doi mat khau", "5. Bat / tat mau giao dien", "6. Xem nhat ky (log)"
    };
    int c;
    while ((c = showMenu("HE THONG", ITEMS, 6)) > 0) {
        switch (c) {
            case 1: if (allow(ACT_BACKUP)) backupUI(); break;
            case 2: if (allow(ACT_RESTORE)) restoreUI(); break;
            case 3: if (allow(ACT_MANAGE_ACCOUNTS)) accountsUI(); break;
            case 4: if (allow(ACT_CHANGE_PASSWORD)) changePasswordUI(); break;
            case 5: toggleColorUI(); break;
            case 6: if (allow(ACT_MANAGE_ACCOUNTS)) viewLogUI(); break;
        }
    }
}

void Menu::backupUI() {
    UI::printTitle("SAO LUU DU LIEU");
    if (lib.dirty && !lib.save()) {
        UI::printMessage("Khong ghi duoc du lieu hien tai, huy sao luu", false);
        return;
    }
    bool ok = lib.backup(Date::today());
    UI::printMessage(ok ? "Da sao luu vao " + lib.dir() + "/backup/" : "Sao luu that bai", ok);
}

void Menu::restoreUI() {
    UI::printTitle("PHUC HOI TU SAO LUU");
    DynamicArray<std::string> list = lib.listBackups();
    if (list.empty()) {
        UI::printMessage("Chua co ban sao luu nao", false);
        return;
    }
    for (int i = 0; i < list.size(); ++i) std::cout << "  " << i + 1 << ". " << list[i] << '\n';
    int c = UI::inputInt("Chon ban sao luu (0 = huy): ", 0, list.size());
    if (c <= 0) return;
    if (!UI::confirm("Du lieu hien tai se bi ghi de. Tiep tuc?")) return;
    std::string err;
    if (lib.restore(list[c - 1], err)) UI::printMessage("Da phuc hoi du lieu ngay " + list[c - 1], true);
    else UI::printMessage(err, false);
}

// In LOG_LINES_SHOWN dòng cuối của file log (giữ vòng tròn các dòng gần nhất)
void Menu::viewLogUI() {
    UI::printTitle("NHAT KY THAO TAC (" + std::to_string(LOG_LINES_SHOWN) + " dong cuoi)");
    FILE* f = fopen(Logger::filePath().c_str(), "r");
    if (!f) {
        UI::printMessage("Chua co nhat ky", false);
        return;
    }
    std::string ring[LOG_LINES_SHOWN];
    int total = 0;
    char buf[512];
    while (fgets(buf, sizeof buf, f)) ring[total++ % LOG_LINES_SHOWN] = buf;
    fclose(f);
    int start = total > LOG_LINES_SHOWN ? total - LOG_LINES_SHOWN : 0;
    for (int i = start; i < total; ++i) std::cout << ring[i % LOG_LINES_SHOWN];
    std::cout << "(Tong " << total << " dong trong " << Logger::filePath() << ")\n";
}

void Menu::accountsUI() {
    static const char* const ITEMS[] = {"1. Danh sach tai khoan", "2. Them tai khoan", "3. Dat lai mat khau", "4. Xoa tai khoan"};
    int c;
    while ((c = showMenu("QUAN LY TAI KHOAN", ITEMS, 4)) > 0) {
        if (c == 1) {
            static const int W[3] = {20, 10, 12};
            static const std::string HEAD[3] = {"Tai khoan", "Vai tro", "CMND"};
            UI::printLine(W, 3);
            UI::printRow(HEAD, W, 3);
            UI::printLine(W, 3);
            lib.accounts.forEach([&](const std::string&, Account& a) {
                std::string row[3] = {a.username, Auth::roleName(a.role), a.cmnd};
                UI::printRow(row, W, 3);
            });
            UI::printLine(W, 3);
        } else if (c == 2) {
            std::string user = UI::inputString("Ten dang nhap: ", USERNAME_LEN);
            if (user.empty()) continue;
            std::string pw = UI::inputPassword("Mat khau (>= 6 ky tu): ");
            if (pw.size() < 6) {
                UI::printMessage("Mat khau toi thieu 6 ky tu", false);
                continue;
            }
            int role = UI::inputInt("Vai tro (0 = Admin, 1 = Thu thu, 2 = Doc gia): ", 0, 2);
            if (role < 0) continue;
            std::string cmnd = role == ROLE_READER ? UI::inputString("CMND doc gia: ", CMND_LEN) : "";
            commit(Auth::addAccount(lib, Auth::makeAccount(user, pw, role, cmnd)));
        } else if (c == 3) {
            std::string user = UI::inputString("Tai khoan: ", USERNAME_LEN);
            if (!user.empty()) commit(Auth::resetPassword(lib, user, UI::inputPassword("Mat khau moi: ")));
        } else if (c == 4) {
            std::string user = UI::inputString("Tai khoan can xoa: ", USERNAME_LEN);
            if (!user.empty() && UI::confirm("Xac nhan xoa tai khoan " + user + "?"))
                commit(Auth::removeAccount(lib, user, session.username));
        }
    }
}

void Menu::changePasswordUI() {
    UI::printTitle("DOI MAT KHAU");
    std::string oldPw = UI::inputPassword("Mat khau hien tai: ");
    std::string newPw = UI::inputPassword("Mat khau moi (>= 6 ky tu): ");
    std::string again = UI::inputPassword("Nhap lai mat khau moi: ");
    if (newPw != again) {
        UI::printMessage("Hai lan nhap mat khau moi khong khop", false);
        return;
    }
    commit(Auth::changePassword(lib, session.username, oldPw, newPw));
}

void Menu::toggleColorUI() {
    lib.config.useColor = !lib.config.useColor;
    UI::setColor(lib.config.useColor);
    lib.config.save(lib.dir() + "/config.txt");
    UI::printMessage(lib.config.useColor ? "Da bat mau giao dien" : "Da tat mau giao dien", true);
}
