#include <iostream>

void swap(int& x, int& y) {
  int temp = x;
  x = y;
  y = temp;
}

int main() {
  int i = 0, j = 1;
  swap(i, j);
  std::cout << "i=" << i << ", j=" << j << '\n';
  return 0;
}
