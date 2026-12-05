#include <iostream>

int* chooseValue(int index) {
	static int values[3] = {10, 20, 30};
	if (index < 0 || index >= 3) {
		return 0;
	}
	return &values[index];
}

int addValues(int x, int y) {
	return x + y;
}

int substractValues(int x, int y) {
	return x - y;
}

int main() {
	int a = 10, b = 20, c = 30, d = 40;
	int* items[4] = {&a, &b, &c, &d};

	int* (*p)[4] = &items;

	for (int i = 0; i < 4; ++i) {
		std::cout << *((*p)[i]) << ' ';
	}
	std::cout << '\n';
	int* (*t)(int) = 0;
	typedef int* (*F)(int);
	F f = t;

	std::cout << "t==f:" << (t == f) << '\n';
	t = chooseValue;
	f = t;
	int* result = f(1);
	if (result == 0) {
		std::cout << "索引无效\n";
		return 1;
	}
	std::cout << "result=" << *result << '\n';
	int (*(*g)[10])(int, int) = 0;
	typedef int (*G[10])(int, int);
	G* pg = g;

	std::cout << "g==pg:" << (g == pg) << '\n';
	G functions = {addValues, substractValues};

	g = &functions;
	pg = g;

	std::cout << "add=" << (*pg)[0](10, 3) << '\n';
	std::cout << "substract=" << (*pg)[1](10, 3) << '\n';
	return 0;
}
