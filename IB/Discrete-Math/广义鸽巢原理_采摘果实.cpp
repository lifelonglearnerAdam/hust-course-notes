#include <iostream>

using namespace std;

int main() {
    int k, m;
    cin >> k >> m;

    /********* Begin *********/
    // Worst-case thinking:
    // To AVOID having M fruits of the same type,
    // you can pick at most (M-1) from each of the K types.
    // That's K * (M-1) fruits total, and still no type has M.
    //
    // Then pick ONE more fruit. No matter what type it is,
    // that type will reach M. Goal achieved.
    //
    // So the minimum number is: K * (M - 1) + 1

    int ans = k * (m - 1) + 1;
    cout << ans << endl;
    /********* End *********/

    return 0;
}
