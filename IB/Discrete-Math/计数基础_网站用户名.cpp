#include <iostream>
#include <cmath>

using namespace std;

long long calculateTotalUsernames() {
    /********* Begin *********/
    // Rule 1: 4 lowercase letters (a-z)
    // Each position has 26 choices, so 26^4
    long long rule1 = 26 * 26 * 26 * 26;   // 26^4 = 456976

    // Rule 2: 1 uppercase letter (A-Z) + 2 digits (0-9)
    // 26 choices for letter, 10 each for two digits
    long long rule2 = 26 * 10 * 10;        // 2600

    // Addition rule: two mutually exclusive cases, add them up
    return rule1 + rule2;                  // 456976 + 2600 = 459576
    /********* End *********/
}

int main() {
    cout << calculateTotalUsernames() << endl;
    return 0;
}
