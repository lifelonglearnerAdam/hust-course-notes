#include <iostream>
#include <vector>
#include <cmath>

using namespace std;

int main() {
    int n;
    cin >> n;
    
    vector<pair<int, int>> points(n);
    for(int i = 0; i < n; i++) {
        cin >> points[i].first >> points[i].second;
    }

    /********* Begin *********/
    // Step 1: Prepare 4 "boxes", one for each parity type
    // type = (x parity) * 2 + (y parity)
    // e.g. x=even(0), y=even(0) -> type 0
    //      x=even(0), y=odd(1)  -> type 1
    //      x=odd(1),  y=even(0) -> type 2
    //      x=odd(1),  y=odd(1)  -> type 3
    int saved_x[4] = {0};    // saved_x[t] = x of the 1st point in type t
    int saved_y[4] = {0};    // saved_y[t] = y of the 1st point in type t
    bool has[4] = {false};   // has[t] = whether we already have a point of type t

    for (int i = 0; i < n; i++) {
        int x = points[i].first;
        int y = points[i].second;

        // Get parity: 0=even, 1=odd
        // ((x % 2) + 2) % 2  handles negative numbers safely
        // e.g. x=-3: (-3%2)=-1, (-1+2)%2=1 -> odd, correct!
        int px = ((x % 2) + 2) % 2;   // 0 if x is even, 1 if x is odd
        int py = ((y % 2) + 2) % 2;   // 0 if y is even, 1 if y is odd
        int type = px * 2 + py;       // combine into 0, 1, 2, or 3

        if (has[type]) {
            // Found a match! Two points with the SAME parity type
            // Their midpoint has integer coordinates
            cout << saved_x[type] << " " << saved_y[type] << "\n";
            cout << x << " " << y << "\n";
            break;                     // We only need ONE pair, stop here
        } else {
            // First time seeing this type, save the point
            saved_x[type] = x;
            saved_y[type] = y;
            has[type] = true;
        }
    }
    /********* End *********/

    return 0;
}
