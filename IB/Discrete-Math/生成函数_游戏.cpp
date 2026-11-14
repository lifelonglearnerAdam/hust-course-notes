#include <iostream>
#include <vector>
#include <algorithm>

using namespace std;

int main() {
    int n;
    cin >> n;
    vector<int> a_stones(n);
    for(int i = 0; i < n; i++) {
        cin >> a_stones[i];
    }

    int m;
    cin >> m;
    vector<int> b_stones(m);
    for(int i = 0; i < m; i++) {
        cin >> b_stones[i];
    }

    /********* Begin *********/
    vector<int> result(1001, 0);

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < m; j++) {
            result[a_stones[i] + b_stones[j]]++;
        }
    }

    for (int k = 0; k <= 1000; k++) {
        if (result[k] > 0) {
            cout << k << " " << result[k] << endl;
        }
    }
    /********* End *********/

    return 0;
}
