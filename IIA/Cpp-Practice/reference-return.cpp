#include <iostream>

// 返回数组元素的引用，使调用结果可以用于赋值。
int& get(int* p, int index) {
  return p[index];
}

int main() {
  int a[10];

  for (int i = 0; i < 10; ++i) {
    get(a, i) = i; // 实际修改的是a[i]。
    std::cout << a[i] << ' ';
  }

  std::cout << '\n';
  return 0;
}
