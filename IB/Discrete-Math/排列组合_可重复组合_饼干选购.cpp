#include <iostream>

using namespace std;

int main() {
    int n, k;
    cin >> n >> k;

    /********* Begin *********/
    // Formula: C(N+K-1, K)  or  C(N+K-1, N-1)
    // Stars and bars: K stars, N-1 bars => total K+N-1 positions
    // Choose K positions for stars

    int m = n + k - 1;              // total positions
    int r = k;                      // choose k positions for stars
    if (r > m - r) r = m - r;       // use smaller r for faster calculation

    // C(m, r) = m*(m-1)*...*(m-r+1) / r!
    long long ans = 1;
    for (int i = 0; i < r; i++) {
        ans = ans * (m - i) / (i + 1);
    }

    cout << ans << endl;
    /********* End *********/

    return 0;
}
