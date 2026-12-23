#!/bin/sh
# Kiểm thử đầu-cuối: chạy chương trình thật với dữ liệu nhập từ bàn phím giả lập (pipe),
# trên một thư mục làm việc tạm có dữ liệu mẫu. Chạy bằng: make e2e
set -u
ROOT=$(pwd)
WORK="$ROOT/bin/e2e"
rm -rf "$WORK" && mkdir -p "$WORK/data/sample" "$WORK/data/backup"
cp "$ROOT"/data/sample/*.txt "$WORK/data/sample/" && cp "$ROOT/data/config.txt" "$WORK/data/"
cd "$WORK" || exit 1
PASS=0
FAIL=0

# run "<mô tả>" "<input>" "<chuỗi phải có trong output>"...
run() {
    desc=$1; input=$2; shift 2
    out=$(printf "$input" | "$ROOT/bin/library" 2>&1 | sed 's/\x1b\[[0-9;]*m//g')
    for expect in "$@"; do
        if ! printf '%s' "$out" | grep -qF -- "$expect"; then
            echo "  [FAIL] $desc: thieu \"$expect\""
            FAIL=$((FAIL + 1))
            return
        fi
    done
    echo "  [PASS] $desc"
    PASS=$((PASS + 1))
}

run "Lan chay dau nap du lieu mau" "admin\nadmin123\n0\n" \
    "Nhap thanh cong 60 dong" "Nhap thanh cong 25 dong" "Nhap thanh cong 48 dong" "Xin chao admin"
run "Dang nhap sai 3 lan thi thoat" "admin\nx\nadmin\ny\nadmin\nz\n" "Dang nhap that bai"
run "Them sach va tim theo ISBN" "admin\nadmin123\n1\n1\n9786049999991\nKiem thu phan mem\nTac gia E2E\nCNTT\n2024\n3\n4\n9786049999991\n0\n0\n" \
    "Da them sach 9786049999991" "Kiem thu phan mem"
run "Du lieu duoc luu sau khi thoat" "admin\nadmin123\n1\n4\n9786049999991\n0\n0\n" "Kiem thu phan mem" "Da nap 61 sach"
run "Them sach trung ISBN bi tu choi" "admin\nadmin123\n1\n1\n9786049999991\n0\n0\n" "Da ton tai sach co ISBN 9786049999991"
run "Autocomplete Trie" "admin\nadmin123\n1\n7\nlap trinh\n\n0\n0\n" "Lập trình C++ căn bản" "Trie"
run "Them doc gia sai email" "admin\nadmin123\n2\n1\n079099999999\nDoc gia E2E\nsai-email\n0912345678\n0\n0\n0\n" "Email khong hop le"
run "Lap phieu muon va tra sach" "thuthu\nthuthu123\n3\n1\n079201234567\n9786049999991\n\n2\n2\n079201234567\n9786049999991\n\n0\n0\n" \
    "Lap phieu PM00049" "Tra sach dung han"
run "Rang buoc: sach khong ton tai" "thuthu\nthuthu123\n3\n1\n079201234567\n9786040000000\n\n0\n0\n" "Khong tim thay sach co ISBN"
run "Thong ke top 10" "admin\nadmin123\n4\n4\n0\n0\n" "TOP 10 SACH" "Kinh tế vĩ mô"
run "Goi y BFS cung the loai" "admin\nadmin123\n5\n1\n9786041000137\n0\n0\n" "An toàn thông tin"
run "Doc gia khong duoc them sach" "docgia\ndocgia123\n1\n1\n0\n0\n" "khong co quyen"
run "Sao luu du lieu" "admin\nadmin123\n6\n1\n0\n0\n" "Da sao luu"
run "Xuat bao cao" "admin\nadmin123\n4\n6\n\n1\n\n0\n0\n" "Da ghi file data/reports/baocao_"

echo "e2e: $PASS passed, $FAIL failed"
[ "$FAIL" -eq 0 ]
