#include <iostream>
#include <vector>

using namespace std;

int main() {
    int n;
    cin >> n;

    /********* Begin *********/
    const int MOD = 1000000007;

    long long pow3 = 1;
    for (int i = 0; i < n; i++) {
        pow3 = (pow3 * 3) % MOD;
    }

    long long sign = (n % 2 == 0) ? 1 : -1;

    long long ans = (pow3 - sign) % MOD;
    if (ans < 0) ans += MOD;

    ans = ans * 250000002 % MOD;

    cout << ans << endl;
    /********* End *********/

    return 0;
}
