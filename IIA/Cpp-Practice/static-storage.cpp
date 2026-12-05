#include <iostream>

class A {
public:
  int i;
} a1; // 定义全局对象a1。

void test1() {
  static A a2; // 定义静态局部对象a2。

  std::cout << "a1.i = " << a1.i << '\n';
  std::cout << "a2.i = " << a2.i << '\n';
}

int main() {
  test1();
  return 0;
}
