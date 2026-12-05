#include <iostream>

int main() {
	char c = '1';
	const char cc = 'a';

	char* pc = &c;
	std::cout << "*pc=" << *pc << '\n';
	*pc = 'b';
	std::cout << "c=" << c << ",  cc =" << cc << '\n';
	const char* pcc = 0;

	pcc = &c;
	std::cout << "*pcc=" << *pcc << '\n';

	pcc = &cc;
	std::cout << "*pcc=" << *pcc << '\n';
	char* const cpc = &c;
	*cpc = 'd';
	std::cout << "c=" << c << '\n';

	const char* const cpcc = &cc;
	std::cout << "*cpcc=" << *cpcc << '\n';
	*pc = "ABCD"[2];
	std::cout << "c=" << c << '\n';
	char* const* pcpc = &cpc;
	std::cout << "*cpc=" << *cpc << '\n';
	std::cout << "**pcpc=" << **pcpc << '\n';

	**pcpc = 'z';
	std::cout << "c=" << **pcpc << '\n';
	char other = 'x';
	pc = &other;
	**pcpc = *pc;
	std::cout << "c=" << c << '\n';
	c = 'm';
	*pc = **pcpc;
	std::cout << "other=" << other << ", c=" << c << '\n';
	pc = *pcpc;
	*pc = 'q';
	std::cout << "other=" << other << ", c=" << c << '\n';
	pcpc = &cpc;
	char* const* const pccp = &cpc;
	std::cout << "**pccp=" << **pccp << '\n';
	return 0;
}
