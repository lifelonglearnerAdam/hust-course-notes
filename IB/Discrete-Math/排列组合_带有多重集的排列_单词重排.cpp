#include <iostream>
#include <string>
#include <vector>
#include <map>

using namespace std;

int main() {
    string s;
    cin >> s;

    /********* Begin *********/
    int n = s.length();                 // total length of string

    // Step 1: count how many times each letter appears (26 uppercase letters)
    int cnt[26] = {0};                  // cnt[0]='A', cnt[1]='B', ..., cnt[25]='Z'
    for (int i = 0; i < n; i++) {
        cnt[s[i] - 'A']++;              // subtract 'A' to map letter to index 0~25
    }

    // Step 2: compute n! (factorial of total length)
    int numerator = 1;                  // numerator = n!
    for (int i = 1; i <= n; i++) {
        numerator = numerator * i;
    }

    // Step 3: compute denominator = n1! * n2! * ... * nk!
    int denominator = 1;
    for (int i = 0; i < 26; i++) {
        if (cnt[i] > 1) {              // only need to multiply for letters appearing 2+ times
            int fact = 1;
            for (int j = 1; j <= cnt[i]; j++) {
                fact = fact * j;       // fact = cnt[i]!
            }
            denominator = denominator * fact;
        }
    }

    // Step 4: answer = n! / (n1! * n2! * ...)
    cout << numerator / denominator << endl;
    /********* End *********/

    return 0;
}
