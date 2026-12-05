"""Check a compiled P1242 program against an independent shortest-path oracle."""

from collections import deque
from itertools import product
from pathlib import Path
import re
import subprocess
import sys


MOVE = re.compile(r"move ([1-9][0-9]*) from ([ABC]) to ([ABC])")


def state_input(state):
    lines = []
    for peg in range(3):
        disks = [i + 1 for i in reversed(range(len(state))) if state[i] == peg]
        lines.append(" ".join(map(str, [len(disks)] + disks)))
    return lines


def distances(start):
    # 不用待测算法的递推式：BFS 每次只挪柱顶的一个盘，首次到达就是最短路。
    todo = deque([start])
    dist = {start: 0}
    while todo:
        state = todo.popleft()
        for disk, src in enumerate(state):
            smaller = state[:disk]
            if src in smaller:
                continue
            for dst in range(3):
                if dst == src or dst in smaller:
                    continue
                nxt = state[:disk] + (dst,) + state[disk + 1 :]
                if nxt not in dist:
                    dist[nxt] = dist[state] + 1
                    todo.append(nxt)
    return dist


def check(binary, start, goal, optimal):
    data = "\n".join([str(len(start))] + state_input(start) + state_input(goal)) + "\n"
    run = subprocess.run([binary], input=data, capture_output=True, text=True, check=True, timeout=5)
    lines = run.stdout.splitlines()
    if not lines or lines[-1] != str(optimal) or len(lines) - 1 != optimal:
        raise ValueError(f"Incorrect move count: {start=} {goal=} {optimal=}")
    state = list(start)
    for line in lines[:-1]:
        match = MOVE.fullmatch(line)
        if not match:
            raise ValueError(f"Invalid output format: {line!r}")
        disk = int(match[1]) - 1
        src, dst = map("ABC".index, match.group(2, 3))
        if not 0 <= disk < len(state) or src == dst or state[disk] != src:
            raise ValueError(f"Invalid source or disk: {line!r}")
        if src in state[:disk] or dst in state[:disk]:
            raise ValueError(f"Move blocked by a smaller disk: {line!r}")
        state[disk] = dst
    if tuple(state) != goal:
        raise ValueError(f"Wrong final state: {state=} {goal=}")


def main():
    binary = Path(sys.argv[1]).resolve()
    pairs = 0
    for n in (1, 2, 3):
        for start in product(range(3), repeat=n):
            for goal, optimal in distances(start).items():
                check(binary, start, goal, optimal)
                pairs += 1
    print(f"BFS verified {pairs} start/goal pairs (1-3 disks).")

    cases = [
        ("official sample", (0, 0, 0, 1, 1), (2, 0, 1, 1, 1), 7),
        ("indirect wins", (1, 1, 0), (0, 0, 1), 5),
        ("identical", (0,) * 45, (0,) * 45, 0),
        ("45 disks, short answer", (2,) * 44 + (0,), (2,) * 44 + (1,), 1),
        ("maximum allowed answer", (0,) * 15, (1,) * 15, 32767),
    ]
    for name, start, goal, optimal in cases:
        check(binary, start, goal, optimal)
        print(f"{name}: {optimal} legal moves")


if __name__ == "__main__":
    main()
