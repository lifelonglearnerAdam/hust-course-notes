#!/usr/bin/env python3
"""Compare both SAT executables with exhaustive search on small, generated CNFs."""
from itertools import combinations, product
from pathlib import Path
from subprocess import CalledProcessError, TimeoutExpired, run
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]


def cases():
    # All non-empty subsets of the four unit and four binary clauses on x1, x2.
    pairs = [(x, y) for x, y in product((1, -1), (2, -2))]
    pool = [(1,), (-1,), (2,), (-2,), *pairs]
    for size in range(1, len(pool) + 1):
        for clauses in combinations(pool, size):
            yield 2, clauses
    # No unit clauses: the full set is UNSAT; removing one leaves one witness.
    triples = list(product((1, -1), (2, -2), (3, -3)))
    yield 3, triples
    for i in range(len(triples)):
        yield 3, triples[:i] + triples[i + 1:]


def satisfies(clauses, values):
    return all(any(values[abs(lit) - 1] == (lit > 0) for lit in clause) for clause in clauses)


def verify(nvars, clauses, expected, lines):
    status, = [line for line in lines if line.startswith('s ')]
    if status != f's {int(expected)}':
        raise ValueError(f'{status}; expected SAT={expected}')
    models = [line[2:].split() for line in lines if line.startswith('v ')]
    if not expected:
        if models:
            raise ValueError('UNSAT result included a witness')
        return
    model, = models
    literals = sorted(map(int, model), key=abs)
    if [abs(lit) for lit in literals] != list(range(1, nvars + 1)):
        raise ValueError('incomplete or invalid witness')
    if not satisfies(clauses, [lit > 0 for lit in literals]):
        raise ValueError('witness violates an input clause')


def main():
    checked = 0
    with TemporaryDirectory() as directory:
        path = Path(directory) / 'example.cnf'
        result = path.with_suffix('.res')
        for nvars, clauses in cases():
            expected = any(satisfies(clauses, values) for values in product((False, True), repeat=nvars))
            cnf = f'p cnf {nvars} {len(clauses)}\n' + ''.join(' '.join(map(str, c)) + ' 0\n' for c in clauses)
            path.write_text(cnf, encoding='ascii')
            for binary in ('sat', 'sat-basic'):
                result.unlink(missing_ok=True)
                try:
                    run([ROOT / binary, path, '1000'], capture_output=True, check=True, timeout=5)
                    verify(nvars, clauses, expected, result.read_text(encoding='ascii').splitlines())
                except (ValueError, OSError, CalledProcessError, TimeoutExpired) as error:
                    raise SystemExit(f'{binary}: {error}\n{cnf}') from error
            checked += 1
    print(f'PASS: {checked} generated formulas per solver; SAT witnesses satisfy every clause.')


if __name__ == '__main__':
    main()
