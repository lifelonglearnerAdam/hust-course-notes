#include <iostream>

void tile(int top, int left, int size, int usedRow, int usedCol);

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int k, usedRow, usedCol;
    if (!(std::cin >> k >> usedRow >> usedCol)) {
        return 1;
    }
    int size = 1;
    for (int i = 0; i < k; ++i) {
        size *= 2;
    }
    tile(1, 1, size, usedRow, usedCol);
    return 0;
}

// 铺满当前棋盘，但不碰 (usedRow, usedCol)。坐标始终以整张棋盘为准。
void tile(int top, int left, int size, int usedRow, int usedCol) {
    const int half = size / 2;
    const int splitRow = top + half;
    const int splitCol = left + half;

    // 象限顺序：左上 0，右上 1，左下 2，右下 3。
    int q = 0;
    if (usedRow >= splitRow) q += 2;
    if (usedCol >= splitCol) q += 1;

    // 每个象限靠中心的那一格。这两个数组始终只表示中心坐标。
    const int centerRow[4] = {splitRow - 1, splitRow - 1, splitRow, splitRow};
    const int centerCol[4] = {splitCol - 1, splitCol, splitCol - 1, splitCol};
    const int corner = 3 - q;
    std::cout << centerRow[corner] << ' ' << centerCol[corner] << ' ' << q + 1 << '\n';

    if (size == 2) return;

    // 分派四个子任务：一块沿用原来的已占格，另外三块用中心毯盖住的格。
    int childUsedRow[4], childUsedCol[4];
    for (int i = 0; i < 4; ++i) {
        if (i == q) {
            childUsedRow[i] = usedRow;
            childUsedCol[i] = usedCol;
        } else {
            childUsedRow[i] = centerRow[i];
            childUsedCol[i] = centerCol[i];
        }
    }
    tile(top,      left,     half, childUsedRow[0], childUsedCol[0]);
    tile(top,      splitCol, half, childUsedRow[1], childUsedCol[1]);
    tile(splitRow, left,     half, childUsedRow[2], childUsedCol[2]);
    tile(splitRow, splitCol, half, childUsedRow[3], childUsedCol[3]);
}
