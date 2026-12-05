#include <iostream>

int main() {
	int count;

	std::cout << "需要输入多少个整数?";
	if (!(std::cin >> count) || count < 0) {
		std::cout << "请输入非负整数作为数量。\n";
		return 1;
	}

	std::cout << "接下来需要输入" << count << "个整数。\n";
	long long sum = 0;

	for (int i = 0; i < count; ++i) {
		int value;
		if (!(std::cin >> value)) {
			std::cout << "输入格式错误，请输入整数。\n";
			return 1;
		}
		sum += value;
	}

	std::cout << "这些整数的和是: " << sum << '\n';
	return 0;
}
