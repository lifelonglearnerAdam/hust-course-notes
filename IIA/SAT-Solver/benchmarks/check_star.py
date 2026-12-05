"""Count solutions for a single asterisk Sudoku (up to two)."""
import argparse

STAR = (13, 20, 24, 37, 40, 43, 56, 60, 67)
ALL = (1 << 9) - 1
GROUPS = [tuple(r * 9 + c for c in range(9)) for r in range(9)]
GROUPS += [tuple(r * 9 + c for r in range(9)) for c in range(9)]
GROUPS += [tuple((br * 3 + r) * 9 + bc * 3 + c
                 for r in range(3) for c in range(3))
           for br in range(3) for bc in range(3)]
GROUPS += [STAR]
MEMBERSHIP = [tuple(g for g, cells in enumerate(GROUPS) if i in cells)
              for i in range(81)]


def count_solutions(puzzle):
    """MRV 完整回溯，计数到2即停止；返回1时已穷尽所有其他分支。"""
    if len(puzzle) != 81 or not set(puzzle) <= set('.123456789'):
        raise ValueError('Expected 81 digits (1-9) or dots')
    board = [0 if c == '.' else int(c) for c in puzzle]
    used = [0] * len(GROUPS)
    for i, value in enumerate(board):
        if not value:
            continue
        bit = 1 << (value - 1)
        if any(used[g] & bit for g in MEMBERSHIP[i]):
            return 0, None, 0
        for g in MEMBERSHIP[i]:
            used[g] |= bit
    count = 0
    first = None
    nodes = 0

    def visit():
        nonlocal count, first, nodes
        nodes += 1
        best, mask, width = -1, 0, 10
        for i, value in enumerate(board):
            if value:
                continue
            excluded = 0
            for g in MEMBERSHIP[i]:
                excluded |= used[g]
            candidates = ALL & ~excluded
            size = candidates.bit_count()
            if size == 0:
                return
            if size < width:
                best, mask, width = i, candidates, size
                if size == 1:
                    break
        if best < 0:
            count += 1
            if first is None:
                first = ''.join(str(v) for v in board)
            return
        while mask and count < 2:
            bit = mask & -mask
            mask -= bit
            board[best] = bit.bit_length()
            for g in MEMBERSHIP[best]:
                used[g] |= bit
            visit()
            for g in MEMBERSHIP[best]:
                used[g] &= ~bit
            board[best] = 0

    visit()
    return count, first, nodes


def valid_solution(puzzle, solution):
    return (solution is not None and len(solution) == 81
            and all(set(solution[i] for i in cells) == set('123456789')
                    for cells in GROUPS)
            and all(c == '.' or c == solution[i] for i, c in enumerate(puzzle)))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('puzzle', help='81 cells in row order; use dots for empty cells')
    puzzle = parser.parse_args().puzzle
    try:
        count, first, nodes = count_solutions(puzzle)
    except ValueError as error:
        parser.error(str(error))
    if first is not None and not valid_solution(puzzle, first):
        raise RuntimeError('Invalid solution from search')
    print(f'Solutions: {("0", "1", "2 or more")[count]} (search nodes: {nodes})')
    if first is not None:
        print(first)
