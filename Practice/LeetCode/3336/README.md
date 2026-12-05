# 两个不相交的子序列怎样得到相同的 GCD？

[LeetCode 3336 原题](https://leetcode.com/problems/find-the-number-of-subsequences-with-equal-gcd/)要求统计**有序**的子序列对。拿 `[6, 6]` 来看：两个位置各给一边，交换左右算另一种，所以答案是 2。一个位置不能同时给两边。

[`solution.c`](solution.c) 用一对 GCD 作下标，0 表示这一边还没选数。从 `dp[0][0] = 1` 开始，每读到一个数，都把“不选、给左边、给右边”的贡献放到一张清零的新表里。只读旧表，才能保证一个位置不被用两次。最后把 `dp[g][g]` 中 `g > 0` 的项加起来，对 1,000,000,007 取模。

若最大值为 `M`，预计算 GCD 表后，处理 `n` 个数需要 `O(n M²)` 次状态更新，空间为 `O(M²)`。[`example.c`](example.c) 给评测函数补了命令行入口。在本目录运行：

```sh
cc -std=c11 -O2 solution.c example.c -o /tmp/gcd-pairs
/tmp/gcd-pairs 6 6
```

输出应为 `2`。仓库的自检还会对小数组枚举所有分配，再和 C 程序的结果比对。
