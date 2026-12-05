#include <iostream>

int f(int x) {
	return x;
}

int& g(int& x) {
	return x;
}
int main() {
	int i = 1024;
	int& ri_1 = i;

	ri_1  = 20;
	std::cout << "i=" << i << '\n';
	std::cout << "ri_1" << ri_1 << '\n';
	std::cout << "same address=" << (&ri_1 == &i) << '\n';
	const int ci = 1024;
	const int& ri_2 = ci;
	std::cout << "ci=" << ci << ", ri_2=" << ri_2 << '\n';
	double d = 3.14;
	const int& ri_3 = d;
	std::cout << "d=" << d << ", ri_3=" << ri_3 << '\n';

	d = 8.75;
	std::cout << "d=" << d << ", ri_3=" << ri_3 << '\n';
	const int& ri_4 = i * 2;
	std::cout << "i=" << i << ", ri_4=" << ri_4 << '\n';

	i = 30;
	std::cout << "i=" << i << ", ri_4=" << ri_4 << '\n';
	int& ri_7 = --i;
	std::cout << "i=" << i << ", ri_7=" << ri_7 << '\n';

	ri_7 = 50;
	std::cout << "i=" << i << ", ri_7=" << ri_7 << '\n';
	int& ri_9 = g(i);
	std::cout << "i=" << i << ", ri_9=" << ri_9 << '\n';

	ri_9 = 70;
	std::cout << "i=" << i << ", ri_9=" << ri_9 << '\n';

	d = 3.14;

	const int& cri_1 = i;
	const int& cri_2 = 1;
	const int& cri_3 = d;
	const int& cri_4 = 3.14;

	std::cout << cri_1 << ' ' << cri_2 << ' ' << cri_3 << ' ' << cri_4 << '\n';

	i = 80;
	d = 9.5;

	std::cout << cri_1 << ' ' << cri_2 << ' ' << cri_3 << ' ' << cri_4 << '\n';

	const int& cri_5 = f(i);
	std::cout << "i=" << i << ", cri_5=" << cri_5 << '\n';

	i = 90;
	std::cout << "i=" << i << ", cri_5=" << cri_5 << '\n';

	int&& rri_2 = 1;
	std::cout << "rri_2=" << rri_2 << '\n';

	rri_2 = 2;
	std::cout << "rri_2=" << rri_2 << '\n';

	int&& rri_4 = f(i);
	std::cout << "i=" << i << ", rri_4=" << rri_4 << '\n';

	rri_4 = 100;
	std::cout << "i=" << i << ", rri_4=" << rri_4 << '\n';

	int& ri_10 = rri_4;
	ri_10 = 120;

	std::cout << "rri_4=" << rri_4 << ", ri_10=" << ri_10 << '\n';
	std::cout << "i=" << i << '\n';
	return 0;
}
