#include <iostream>
#include <vector>

using namespace std;

int main() {
    int n, k;
    cin >> n >> k;

    /********* Begin *********/
    const int MOD = 1000000007;

    // Step 1: read forbidden pairs into a 10x10 table
    bool bad[10][10] = {false};            // bad[a][b]=true means "a b" is forbidden
    for (int i = 0; i < k; i++) {
        int a, b;
        cin >> a >> b;
        bad[a][b] = true;
    }

    // Step 2: dp[i][d] = valid passwords of length i, ending with digit d
    // We need up to length n, so n+1 rows; each row has 10 columns (digits 0-9)
    long long dp[1001][10] = {0};

    // Base case: length = 1
    for (int d = 0; d < 10; d++) {
        dp[1][d] = 1;                      // any single digit is a valid password
    }

    // Step 3: build longer passwords one digit at a time
    for (int len = 2; len <= n; len++) {
        for (int now = 0; now < 10; now++) {
            // dp[len][now] = sum of dp[len-1][prev] for all allowed prev
            long long sum = 0;
            for (int prev = 0; prev < 10; prev++) {
                if (bad[prev][now] == false) {   // (prev, now) is NOT forbidden
                    sum = (sum + dp[len-1][prev]) % MOD;
                }
            }
            dp[len][now] = sum;
        }
    }

    // Step 4: answer = sum of all dp[n][d] (any ending digit is ok)
    long long ans = 0;
    for (int d = 0; d < 10; d++) {
        ans = (ans + dp[n][d]) % MOD;
    }

    cout << ans << endl;
    /********* End *********/

    return 0;
}
