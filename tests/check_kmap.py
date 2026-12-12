"""Independent optimum for all 256 three-input Boolean functions."""
from itertools import product
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'IIA/Digital-Logic'))
from solve_kmap import all_covers


def mask(term):
    cells = [0]
    for bit in term:
        digits = [0, 1] if bit == '-' else [int(bit)]
        cells = [2 * cell + b for cell in cells for b in digits]
    return sum(1 << cell for cell in cells)


def check():
    # Add every possible cube once. No prime generation or cover search.
    costs = {0: (0, 0)}
    for cube in product('01-', repeat=3):
        bits = mask(cube)
        for prev, (count, cost) in list(costs.items()):
            candidate = count + 1, cost + 3 - cube.count('-')
            target = prev | bits
            costs[target] = min(candidate, costs.get(target, candidate))
    assert len(costs) == 256
    assert all_covers(iter(()), 3) is None
    for target in range(1, 256):
        cells = (i for i in range(8) if target & (1 << i))
        literals, terms, count = all_covers(cells, 3)
        output = 0
        for term in terms:
            output |= mask(term)
        assert output == target, (target, terms)
        assert count == len(terms)
        assert literals == sum(3 - term.count('-') for term in terms)
        assert (count, literals) == costs[target]
    print('K-map truth tables and minimum covers: 256/256 PASS')

    for assignment in product('01X', repeat=8):
        ones = {i for i, ch in enumerate(assignment) if ch == '1'}
        optional = {i for i, ch in enumerate(assignment) if ch == 'X'}
        solution = all_covers(ones, 3, optional)
        if not ones:
            assert solution is None
            continue
        literals, terms, count = solution
        output = 0
        for term in terms:
            output |= mask(term)
        required = sum(1 << m for m in ones)
        allowed = required | sum(1 << m for m in optional)
        assert output & required == required and output | allowed == allowed
        optimum = min(cost for bits, cost in costs.items()
                      if bits & required == required and bits | allowed == allowed)
        assert (count, literals) == optimum, (assignment, terms)
    print('K-map 0/1/X specifications: 6561/6561 PASS')


if __name__ == '__main__':
    check()
