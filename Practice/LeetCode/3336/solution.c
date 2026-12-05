#include <stdlib.h>
#include <string.h>

#define MOD 1000000007

/**
 * 计算最大公约数（辗转相除法）
 * 例如：gcd(12, 8) = 4
 */
static int gcd(int a, int b) {
    while (b != 0) {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

/**
 * 主函数：统计满足条件的子序列对数量
 *
 * 算法思路：
 * =========
 * 1. 按输入位置滚动两张二维表：dp[g1][g2] = 方案数
 *    - g1：seq1 的 GCD（0 表示 seq1 为空）
 *    - g2：seq2 的 GCD（0 表示 seq2 为空）
 *
 * 2. 初始状态：dp[0][0] = 1（两个序列都为空）
 *
 * 3. 对每个 nums[i]，有三种选择：
 *    a) 不选 nums[i]：状态不变
 *    b) 放入 seq1：g1 更新为 gcd(g1, nums[i])（若 g1=0 则直接为 nums[i]）
 *    c) 放入 seq2：g2 更新为 gcd(g2, nums[i])（若 g2=0 则直接为 nums[i]）
 *
 * 4. 最终答案：累加所有 dp[g][g]（g >= 1），即两个序列 GCD 相等且都非空
 *
 * 状态转移花 O(n * maxVal^2)，另需预计算 GCD 表。
 */
int subsequencePairCount(int* nums, int numsSize) {
    const int* luftomeris = nums;

    // ========== 第一步：找出最大值 ==========
    int maxVal = 0;
    for (int i = 0; i < numsSize; i++) {
        if (nums[i] > maxVal) {
            maxVal = nums[i];
        }
    }

    // ========== 第二步：预计算 GCD 表 ==========
    // gcdTable[i][j] = gcd(i, j)，避免每次转移都递归计算
    // 这是一个重要的优化，否则会超时
    int** gcdTable = (int**)malloc((maxVal + 1) * sizeof(int*));
    for (int i = 0; i <= maxVal; i++) {
        gcdTable[i] = (int*)malloc((maxVal + 1) * sizeof(int));
        for (int j = 0; j <= maxVal; j++) {
            gcdTable[i][j] = gcd(i, j);
        }
    }

    // ========== 第三步：初始化 DP 数组 ==========
    // dp[g1][g2] = 当前状态下的方案数
    // 用 long long 防止累加时溢出
    long long** dp = (long long**)malloc((maxVal + 1) * sizeof(long long*));
    long long** ndp = (long long**)malloc((maxVal + 1) * sizeof(long long*));
    for (int i = 0; i <= maxVal; i++) {
        dp[i] = (long long*)calloc(maxVal + 1, sizeof(long long));
        ndp[i] = (long long*)calloc(maxVal + 1, sizeof(long long));
    }

    // 初始状态：两个序列都为空
    dp[0][0] = 1;

    // ========== 第四步：遍历每个元素，进行状态转移 ==========
    for (int idx = 0; idx < numsSize; idx++) {
        int num = luftomeris[idx];

        // 清空 ndp（新状态数组）
        for (int i = 0; i <= maxVal; i++) {
            memset(ndp[i], 0, (maxVal + 1) * sizeof(long long));
        }

        // 遍历所有可能的状态 (g1, g2)
        for (int g1 = 0; g1 <= maxVal; g1++) {
            for (int g2 = 0; g2 <= maxVal; g2++) {
                if (dp[g1][g2] == 0) continue;  // 跳过方案数为 0 的状态

                long long cnt = dp[g1][g2];

                // ===== 选择 1：不选 nums[idx] =====
                // 状态保持不变
                ndp[g1][g2] = (ndp[g1][g2] + cnt) % MOD;

                // ===== 选择 2：将 nums[idx] 放入 seq1 =====
                // 计算新的 g1
                int ng1;
                if (g1 == 0) {
                    // seq1 还为空，直接用 nums[idx] 作为 GCD
                    ng1 = num;
                } else {
                    // seq1 已有元素，更新 GCD
                    ng1 = gcdTable[g1][num];
                }
                ndp[ng1][g2] = (ndp[ng1][g2] + cnt) % MOD;

                // ===== 选择 3：将 nums[idx] 放入 seq2 =====
                // 计算新的 g2
                int ng2;
                if (g2 == 0) {
                    // seq2 还为空，直接用 nums[idx] 作为 GCD
                    ng2 = num;
                } else {
                    // seq2 已有元素，更新 GCD
                    ng2 = gcdTable[g2][num];
                }
                ndp[g1][ng2] = (ndp[g1][ng2] + cnt) % MOD;
            }
        }

        // 交换 dp 和 ndp，准备下一个元素
        long long** tmp = dp;
        dp = ndp;
        ndp = tmp;
    }

    // ========== 第五步：累加答案 ==========
    // 答案是所有满足 g1 == g2 且 g1 != 0 的状态
    // （两个序列都非空且 GCD 相等）
    long long answer = 0;
    for (int g = 1; g <= maxVal; g++) {
        answer = (answer + dp[g][g]) % MOD;
    }

    // ========== 第六步：释放内存 ==========
    for (int i = 0; i <= maxVal; i++) {
        free(gcdTable[i]);
        free(dp[i]);
        free(ndp[i]);
    }
    free(gcdTable);
    free(dp);
    free(ndp);

    return (int)answer;
}
