#include <iostream>
#include <vector>

using namespace std;

int main() {
    int n;
    cin >> n;
    
    vector<long long> a(n);
    for(int i = 0; i < n; i++) {
        cin >> a[i];
    }

    /********* Begin *********/
    // pos[r] = the first index k where prefix sum S[k] % n == r
    // S[0] = 0, so pos[0] = 0 (empty prefix at beginning)
    vector<int> pos(n, -1);
    pos[0] = 0;

    long long sum = 0;

    for (int i = 0; i < n; i++) {
        sum += a[i];
        int r = sum % n;

        if (pos[r] != -1) {
            int start = pos[r];
            int cnt = i + 1 - start;
            cout << cnt << "\n";
            for (int j = start; j <= i; j++) {
                cout << a[j];
                if (j < i) cout << " ";
            }
            cout << "\n";
            break;
        }

        pos[r] = i + 1;
    }
    /********* End *********/

    return 0;
}
