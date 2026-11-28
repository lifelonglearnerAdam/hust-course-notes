#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int length, count, budget;
    if (!(std::cin >> length >> count >> budget)) {
        return 1;
    }
    std::vector<int> rocks(count);
    for (int& position : rocks) {
        std::cin >> position;
    }

    const auto feasible = [&](int d) {
        int last = 0;
        int removed = 0;
        for (int x : rocks) {
            if (x - last < d || length - x < d) {
                ++removed;
            } else {
                last = x;
            }
        }
        return removed <= budget;
    };

    int low = 1, high = length;
    while (low < high) {
        int mid = low + (high - low + 1) / 2;
        if (feasible(mid)) {
            low = mid;
        } else {
            high = mid - 1;
        }
    }
    std::cout << low << '\n';
    return 0;
}
