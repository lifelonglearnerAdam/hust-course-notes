"""Run the public examples without course packages, private datasets, or notebook outputs."""
import ast
import csv
import hashlib
import importlib.util
from itertools import product
import json
from math import gcd
from pathlib import Path
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]


def load_module(path):
    spec = importlib.util.spec_from_file_location(path.stem, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def data_checks():
    ml = ROOT / 'IIA/Intro-ML'
    for path in sorted(ml.glob('*.ipynb')):
        book = json.loads(path.read_text(encoding='utf-8'))
        assert set(book['metadata']) == {'kernelspec', 'language_info'}, path
        for cell in book['cells']:
            assert not cell['metadata'] and 'attachments' not in cell, path
            if cell['cell_type'] == 'code':
                assert cell['outputs'] == [] and cell['execution_count'] is None, path
                ast.parse(''.join(cell['source']), filename=path.name)
    with (ml/'rooms-demo.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == 6 and all(set(row) == {'id', 'room_type'} for row in rows)
    assert [row['id'] for row in rows] == list('123456')

    logic = ROOT / 'IIA/Digital-Logic'
    with (logic/'comparator/truth-table.tsv').open() as stream:
        rows = list(csv.DictReader(stream, delimiter='\t'))
    assert len(rows) == 256
    seen = set()
    for row in rows:
        x, y = int(row['X'], 2), int(row['Y'], 2)
        assert tuple(int(row[k]) for k in ('Great', 'Equal', 'Less')) == (x > y, x == y, x < y)
        seen.add((x, y))
    assert seen == set(product(range(16), repeat=2))
    for path in (logic/'diagrams').glob('*.svg'):
        root = ET.parse(path).getroot()
        for node in root.iter():
            assert node.tag.rsplit('}', 1)[-1] not in {'script', 'foreignObject', 'image'}, path
            for name, value in node.attrib.items():
                attr = name.rsplit('}', 1)[-1].lower()
                assert not attr.startswith('on') and (attr != 'href' or value.startswith('#')), path


def brute_pairs(numbers):
    total = 0
    for assignment in product(range(3), repeat=len(numbers)):
        a = b = 0
        for side, value in zip(assignment, numbers):
            if side == 1:
                a = gcd(a, value)
            elif side == 2:
                b = gcd(b, value)
        total += a == b != 0
    return total


def program_checks(temp):
    leet = ROOT / 'Practice/LeetCode/3336'
    exe = temp/'pairs'
    subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-O2', leet/'solution.c', leet/'example.c', '-o', exe], check=True)
    for numbers in [(200,), (2, 4, 8, 16, 32, 64), (3, 5, 3, 5, 15), *product((2, 3, 6), repeat=3)]:
        actual = int(subprocess.check_output([exe, *map(str, numbers)], timeout=5))
        assert actual == brute_pairs(numbers), (numbers, actual)

    array = ROOT / 'IIA/Cpp-Practice/owned-array'
    subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', array/'MyArray.cpp', array/'check.cpp', '-o', temp/'array'], check=True)
    subprocess.run([temp/'array'], check=True, timeout=5)
    algo = ROOT / 'IIA/Algorithms'
    subprocess.run(['g++', '-std=c++14', '-Wall', '-Wextra', '-O2', algo/'p1242.cpp', '-o', temp/'hanoi'], check=True)
    subprocess.run([sys.executable, algo/'tests/check_hanoi.py', temp/'hanoi'], check=True, timeout=60)
    for invalid in ('1\n2 1 1\n0\n0\n', '1\n0\n0\n0\n', '46\n'):
        assert subprocess.run([temp/'hanoi'], input=invalid, text=True, capture_output=True, timeout=2).returncode != 0


def certificate_checks(temp):
    bench = ROOT / 'IIA/SAT-Solver/benchmarks'
    sudoku = load_module(bench/'check_star.py')
    assert sudoku.count_solutions('11' + '.' * 79)[0] == 0
    count, solution, _ = sudoku.count_solutions('.' * 81)
    assert count == 2 and sudoku.valid_solution('.' * 81, solution)
    assert sudoku.count_solutions('.' + solution[1:])[:2] == (1, solution)

    verify = load_module(bench/'verify_xor_certificate.py').verify
    cnf, cert = temp/'two-bits.cnf', temp/'proof.json'
    cnf.write_bytes(b'p cnf 2 4\n-1 2 0\n1 -2 0\n1 2 0\n-1 -2 0\n')
    evidence = [{'equation_index': i, 'kind': 'xor_group', 'variables':[1, 2], 'rhs': i,
                 'source_clause_indices': [2*i+1, 2*i+2]} for i in range(2)]
    proof = {'cnf_sha256': hashlib.sha256(cnf.read_bytes()).hexdigest(),
             'selected_equation_indices': [0, 1], 'source_evidence': evidence}
    cert.write_text(json.dumps(proof))
    assert verify(cnf, cert)['verified']
    evidence[1]['source_clause_indices'].pop()
    cert.write_text(json.dumps(proof))
    try:
        verify(cnf, cert)
    except ValueError:
        pass
    else:
        raise AssertionError('Accepted an incomplete XOR group')


if __name__ == '__main__':
    data_checks()
    with tempfile.TemporaryDirectory() as tmp:
        program_checks(Path(tmp))
        certificate_checks(Path(tmp))
    print('Source-only notebooks, logic table, SVGs, GCD pairs, C++ examples and SAT helpers: PASS')
