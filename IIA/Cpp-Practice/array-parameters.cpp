#include <iostream>

void f1(int* p) {
	std::cout << "*p=" << *p << '\n';
}

void f2(int*& pr) {
  std::cout << "*pr=" << *pr << '\n';
}
void f3(int* const& cpr) {
  std::cout << "*cpr=" << *cpr << '\n';
}
void f4(int (&ra)[3]) {
  std::cout << "ra[0]=" << ra[0] << '\n';
  ra[0] = 9;
}
int main() {
	int a[3] = {1, 2, 3};
	f1(a);
  int* ptr = a;
  f2(ptr);
  f3(a);
  f4(a);
  std::cout << "a[0]=" << a[0] << '\n';
	return 0;
}
