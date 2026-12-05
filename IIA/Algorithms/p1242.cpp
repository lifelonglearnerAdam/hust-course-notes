#include <iostream>
#include <stdexcept>
#include <vector>

// P1242 新汉诺塔（本地练习）：先算两条路线的代价，只展开更短的那条。
// state[i] 只存 i 号盘所在的柱号：A=0，B=1，C=2。盘越大编号越大，柱上顺序已经确定。
using State = std::vector<int>;
struct Move {
    int disk, from, to;
};
using Moves = std::vector<Move>;

State readState(int n);
Moves shortestMoves(int n, const State& start, const State& goal);

int main() {

    int n;
    if (!(std::cin >> n) || n < 1 || n > 45) return 1;
    Moves moves;
    try {
        const State start = readState(n);
        const State goal = readState(n);
        moves = shortestMoves(n, start, goal);
    } catch (const std::runtime_error& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    const char pegName[] = "ABC";
    for (const Move& step : moves) {
        std::cout << "move " << step.disk << " from " << pegName[step.from]
                  << " to " << pegName[step.to] << '\n';
    }
    std::cout << moves.size() << '\n';  // 相同摆法没有动作，只输出 0。
}

State readState(int n) {
    State state(n + 1, -1);  // 直接用盘号作下标，0 号位置不用。
    for (int peg = 0; peg < 3; ++peg) {
        int count;
        if (!(std::cin >> count) || count < 0 || count > n) throw std::runtime_error("Invalid peg size");
        for (int i = 0; i < count; ++i) {
            int disk;
            if (!(std::cin >> disk) || disk < 1 || disk > n || state[disk] != -1)
                throw std::runtime_error("Invalid or repeated disk");
            state[disk] = peg;
        }
    }
    for (int disk = 1; disk <= n; ++disk)
        if (state[disk] == -1) throw std::runtime_error("Missing disk");
    return state;
}

int thirdPeg(int a, int b) {
    return 3 - a - b;  // a、b 不同；因为 0+1+2=3，减完剩下第三根柱。
}

// H(m)：完整的一摞从一柱搬到另一柱。H(0)=0，H(m)=2H(m-1)+1。
long long towerCost(int m) {
    return (1LL << m) - 1;  // 2 的 m 次方减 1；n 可达 45，候选代价要用 64 位算。
}

// G(state,m,target)：从任意给定摆法，把 1..m 收拢到 target 的最少步数。
// const State& 表示只读同一份摆法，不复制也不移动盘；两个候选方案才有相同的起跑线。
long long gatherCost(const State& state, int m, int target) {
    if (m == 0) return 0;
    const int from = state[m];
    if (from == target) return gatherCost(state, m - 1, target);
    const int spare = thirdPeg(from, target);
    // 小盘先去 spare 让路，m 走一步，再把已叠好的小塔搬到 m 上。
    return gatherCost(state, m - 1, spare) + 1 + towerCost(m - 1);
}

// 以下两个函数记录实际动作，和上面“只计步”的函数分开。
void moveTower(int m, int from, int to, Moves& out) {
    if (m == 0) return;
    const int spare = thirdPeg(from, to);
    moveTower(m - 1, from, spare, out);
    out.push_back({m, from, to});
    moveTower(m - 1, spare, to, out);
}

void gather(const State& state, int m, int target, Moves& out) {
    if (m == 0) return;
    const int from = state[m];
    if (from == target) {
        gather(state, m - 1, target, out);
        return;
    }
    const int spare = thirdPeg(from, target);
    gather(state, m - 1, spare, out);
    out.push_back({m, from, target});
    moveTower(m - 1, spare, target, out);
}

Moves shortestMoves(int n, const State& start, const State& goal) {
    int k = n;
    while (k > 0 && start[k] == goal[k]) --k;
    if (k == 0) return {};

    // 只看最大的错位盘 k。更大的盘都已就位，留作底座不会挡住小盘。
    const int m = k - 1;
    const int from = start[k], to = goal[k], spare = thirdPeg(from, to);
    const long long direct = gatherCost(start, m, spare) + 1 + gatherCost(goal, m, spare);
    const long long via = gatherCost(start, m, to) + 1 + towerCost(m) + 1 + gatherCost(goal, m, from);

    if (direct > 32767 && via > 32767) throw std::runtime_error("Path exceeds the 32767-move output limit");
    Moves result;
    int lastStack;  // k 就位后，小盘整摞停在哪根柱子上？
    if (direct <= via) {
        gather(start, m, spare, result);
        result.push_back({k, from, to});
        lastStack = spare;
    } else {
        gather(start, m, to, result);
        result.push_back({k, from, spare});
        moveTower(m, to, from, result);
        result.push_back({k, spare, to});
        lastStack = from;
    }

    // 知道“目标摆法 → 收拢”的走法，就能倒放成“收拢 → 目标摆法”。
    // 每次取最后一步（后进先出），保持盘号不变，同时交换起点、终点。
    Moves reverseTail;
    gather(goal, m, lastStack, reverseTail);
    while (!reverseTail.empty()) {
        const Move step = reverseTail.back();
        reverseTail.pop_back();
        result.push_back({step.disk, step.to, step.from});
    }
    return result;
}
