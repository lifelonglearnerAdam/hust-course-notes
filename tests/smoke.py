#!/usr/bin/env python3
"""Small checks for a partial learning archive; this is not full algorithm verification."""
from pathlib import Path
import ast
from itertools import combinations
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent.parent
IGNORED = {'.git', 'build', '.venv', '__pycache__'}
files = [p for p in ROOT.rglob('*') if p.is_file() and not any(part in IGNORED for part in p.parts)]
for path in files:
    if path.suffix.lower() not in {'.c', '.cpp', '.h', '.hpp', '.py', '.md', '.s', '.yml', '.java', '.circ', '.html', '.svg', '.ipynb', '.properties', '.csv', '.tsv', '.txt'} and path.name != 'Makefile':
        continue
    text = path.read_text(encoding='utf-8')
    for pattern in (r'U2025\d{5,}', r'/(?:home|run/media)/[A-Za-z0-9_./-]+', r'-----BEGIN [A-Z ]*PRIVATE KEY-----', r'(?:ghp_|github_pat_)[A-Za-z0-9_]{20,}'):
        if re.search(pattern, text):
            raise SystemExit('Private information check failed: ' + str(path.relative_to(ROOT)))
    if path.suffix == '.py':
        ast.parse(text, filename=str(path))
print('UTF-8, Python syntax and private-information checks: PASS')
subprocess.run([sys.executable, str(ROOT / 'tests/course_resources.py')], check=True, timeout=100)
subprocess.run([sys.executable, str(ROOT / 'tests/check_kmap.py')], check=True, timeout=10)

for directory in ('01-Bits', '02-Average'):
    subprocess.run(['make', '-s', '-C', str(ROOT / 'IIA/Computer-Systems' / directory), 'check'], check=True, timeout=45, stdout=subprocess.DEVNULL)
subprocess.run(['make', '-s', '-C', str(ROOT / 'IIA/Computer-Systems/04-Linking')], check=True, timeout=30, stdout=subprocess.DEVNULL)
print('Selected Linux x86-64 systems examples: PASS')

algorithms = ROOT / 'IIA/Algorithms'
with tempfile.TemporaryDirectory() as directory:
    def compile_problem(name):
        exe = Path(directory) / name
        subprocess.run(['g++', '-std=c++14', '-O2', '-Wall', '-Wextra', str(algorithms / (name + '.cpp')), '-o', str(exe)], check=True, timeout=30)
        return exe

    def run_problem(exe, data):
        return subprocess.check_output([str(exe)], input=data, text=True, timeout=5).splitlines()

    rocks = compile_problem('p2678')
    for length, points in [(10, []), (12, [3, 7, 10]), (15, [2, 4, 6, 7, 12, 14])]:
        for budget in range(len(points) + 1):
            routes = ([0, *kept, length] for kept in combinations(points, len(points) - budget))
            best = max(min(b - a for a, b in zip(route, route[1:])) for route in routes)
            assert run_problem(rocks, f'{length} {len(points)} {budget}\n' + '\n'.join(map(str, points))) == [str(best)]

    tiles = compile_problem('p1228')
    for k in (1, 2, 3):
        size = 2 ** k
        board = {(r, c) for r in range(1, size + 1) for c in range(1, size + 1)}
        for row, col in ((1, 1), (size, 1), (size, size), (1, size), (size // 2, size // 2 + 1)):
            covered = {(row, col)}
            for line in run_problem(tiles, f'{k} {row} {col}\n'):
                r, c, direction = map(int, line.split())
                assert 1 <= direction <= 4
                piece = {(r, c), (r + (-1 if direction <= 2 else 1), c), (r, c + (-1 if direction % 2 else 1))}
                assert piece <= board and covered.isdisjoint(piece)
                covered.update(piece)
            assert covered == board
print('Rock spacing versus exhaustive search; L-tile coverage and orientations: PASS')

sat = ROOT / 'IIA/SAT-Solver'
subprocess.run(['make', '-s', '-C', str(sat), 'all', 'basic'], check=True, timeout=45)
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    cases = [('sat', 'p cnf 1 1\n1 0\n', 's 1'), ('unsat', 'p cnf 1 2\n1 0\n-1 0\n', 's 0')]
    for executable in ('sat', 'sat-basic'):
        for name, cnf, expected in cases:
            input_file = root / (name + '.cnf')
            input_file.write_text(cnf)
            subprocess.run([str(sat / executable), str(input_file), '1000'], check=True, timeout=5, stdout=subprocess.DEVNULL)
            result = input_file.with_suffix('.res').read_text()
            if expected not in result:
                raise SystemExit(f'{executable} failed the tiny {name} case')
print('DPLL / CDCL on two independent tiny CNF cases: PASS')
print('No claim is made that all stored exercises or complete ML experiments have been rerun.')
