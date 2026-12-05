#include "MyArray.h"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <utility>

int main() {
    MyArray original(2);
    original.get(0) = 7;
    MyArray copy(original);
    assert(copy.equals(original) && copy.getP() != original.getP());
    copy.get(1) = 9;
    assert(original.toString() == "7 0" && copy.toString() == "7 9");

    MyArray assigned;
    assigned = copy;
    assert(assigned.equals(copy) && assigned.getP() != copy.getP());
    const auto storage = assigned.getP();
    MyArray moved(std::move(assigned));
    assert(assigned.isEmpty() && moved.getP() == storage);
    original = std::move(moved);
    assert(moved.isEmpty() && original.getP() == storage && original.equals(copy));

    try { original.get(2); return 1; } catch (const std::out_of_range&) {}
    try { MyArray invalid(-1); return 1; } catch (const std::invalid_argument&) {}
    std::cout << "Copy, move and bounds checks passed.\n";
}
