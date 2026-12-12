from functools import lru_cache


def all_covers(minterms, n=4, dont_cares=()):
    """Minimize product count, literals, then lexicographic order."""
    def combine(a, b):
        diff = 0
        pos = -1
        for i in range(n):
            if a[i] != b[i]:
                diff += 1
                pos = i
        if diff == 1:
            return a[:pos] + "-" + a[pos + 1 :]
        return None

    minterms = frozenset(minterms)
    dont_cares = frozenset(dont_cares)
    if minterms & dont_cares:
        raise ValueError("A cell cannot be both required and optional")
    if n < 1 or any(m < 0 or m >= 2**n for m in minterms | dont_cares):
        raise ValueError("Minterms must fit the specified bit width")
    if not minterms:
        return None
    terms = {format(m, f"0{n}b") for m in minterms | dont_cares}
    primes = set()
    while True:
        used = set()
        new = set()
        tlist = sorted(terms)
        for i in range(len(tlist)):
            for j in range(i + 1, len(tlist)):
                c = combine(tlist[i], tlist[j])
                if c:
                    new.add(c)
                    used.add(tlist[i])
                    used.add(tlist[j])
        for t in tlist:
            if t not in used:
                primes.add(t)
        if not new:
            break
        terms = new
    primes = sorted(primes)

    def covers(p, m):
        bits = format(m, f"0{n}b")
        return all(pb == "-" or pb == bb for pb, bb in zip(p, bits))

    cover = {p: {m for m in minterms if covers(p, m)} for p in primes}
    choices = {m: [p for p in primes if m in cover[p]] for m in minterms}

    @lru_cache(maxsize=None)
    def best(remaining):
        if not remaining:
            return 0, 0, ()
        # Every solution must cover this cell. Start with the fewest choices.
        cell = min(remaining, key=lambda m: (len(choices[m]), m))
        options = []
        for prime in choices[cell]:
            count, literals, terms = best(remaining - cover[prime])
            cost = literals + n - prime.count("-")
            options.append((count + 1, cost, tuple(sorted((*terms, prime)))))
        return min(options)

    count, cost, combo = best(minterms)
    return cost, combo, count


def decode(p):
    names = "ABCD"
    lits = []
    for ch, nm in zip(p, names):
        if ch == "1":
            lits.append(nm)
        elif ch == "0":
            lits.append(nm + "'")
    return "".join(lits) if lits else "1"


def show(label, ms):
    best = all_covers(ms)
    if not best:
        print(f"{label}: F=0")
        return
    cost, combo, r = best
    expr = " + ".join(decode(p) for p in combo)
    print(f"{label}: nterms={r} lits={cost}  F={expr}  ms={sorted(ms)}")


def explain(ones, optional, width):
    result = all_covers(ones, width, optional)
    rows = width // 2
    cols = width - rows

    def gray(size):
        return [format(i ^ (i >> 1), f'0{size}b') for i in range(1 << size)]

    print('Gray order; X = optional')
    print('    ' + ' '.join(gray(cols)))
    for row in gray(rows):
        cells = [int(row + col, 2) for col in gray(cols)]
        values = ['X' if m in optional else str(int(m in ones)) for m in cells]
        print(f'{row:>2}  ' + ' '.join(x.center(cols) for x in values))
    if not result:
        print('F = 0')
        return
    cost, terms, count = result
    print('F = ' + ' + '.join(map(decode, terms)))
    print(f'{count} product terms, {cost} literals')
    for term in terms:
        group = [m for m in range(1 << width) if all(
            ch in ('-', bit) for ch, bit in zip(term, format(m, f'0{width}b'))
        )]
        print(f'{term}  {decode(term)}  covers {group}')


def cli():
    import argparse
    parser = argparse.ArgumentParser(description='Explore a 2-4 variable Karnaugh map.')
    parser.add_argument('--bits', type=int, choices=(2, 3, 4), default=4)
    parser.add_argument('--ones', type=int, nargs='*', required=True)
    parser.add_argument('--dc', type=int, nargs='*', default=[])
    args = parser.parse_args()
    try:
        explain(set(args.ones), set(args.dc), args.bits)
    except ValueError as error:
        parser.error(str(error))


if __name__ == "__main__":
    import sys
    if len(sys.argv) > 1:
        cli()
        sys.exit(0)
    for i, ms in enumerate((
        [0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15],
        [1, 3, 4, 5, 6, 7, 9, 11, 12, 13, 14, 15],
    ), 1):
        print(f"=== Q5({i}) ===")
        show("SOP", ms)
        show("F' (for POS)", set(range(16)) - set(ms))

    print("=== Q6 ===")
    fixed1 = {0, 1, 2, 6, 8, 9, 13, 14}
    for a, b in [(0, 0), (0, 1), (1, 0), (1, 1)]:
        ms = set(fixed1)
        if b == 1:
            ms.add(12)
        if a == 1:
            ms.add(10)
        show(f"a={a},b={b}", ms)

    print("=== Q6 b=NOT a ===")
    show("a=0,b=1", fixed1 | {12})
    show("a=1,b=0", fixed1 | {10})
