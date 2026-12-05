#include <iostream>

void f(int* p) {
  std::cout << "f(int*), first = " << p[0] << '\n';
}

void f(const int* p) {
  std::cout << "f(const int*), first = " << p[0] << '\n';
}

int main() {
  int a[2] = {1, 2}; //元素可以修改。
  const int b[2] = {1, 2}; //元素不能修改。

  f(a);
  f(b);

  return 0;
}
