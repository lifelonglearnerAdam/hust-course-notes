#include <iostream>

int main () {
	int a, b;

	std::cout << "请输入两个整数:";
	if (!(std::cin >> a >> b)) {
		std::cout << "输入格式错误，请输入两个整数。\n";
		return 1;
	}
	if (a > b) {
		int temp = a;
		a = b;
		b = temp;
	}

	for (long long i = a; i <= b; ++i) {
		std::cout << i << ' ';
	}
	std::cout << '\n';
	return 0;
}
