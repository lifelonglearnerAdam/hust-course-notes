from itertools import combinations


def all_covers(minterms, n=4):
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

    if not minterms:
        return None
    terms = set(format(m, f"0{n}b") for m in minterms)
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

    cover = {p: set(m for m in minterms if covers(p, m)) for p in primes}
    best = None
    for r in range(1, len(primes) + 1):
        cands = []
        for combo in combinations(primes, r):
            cov = set()
            for p in combo:
                cov |= cover[p]
            if cov >= set(minterms):
                cost = sum(n - p.count("-") for p in combo)
                cands.append((cost, combo, r))
        if cands:
            cands.sort(key=lambda x: (x[0], x[2], x[1]))
            best = cands[0]
            break
    return best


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


print("=== Q5(1) ===")
m1 = [0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 14, 15]
show("SOP", m1)
z1 = [i for i in range(16) if i not in m1]
show("F' (for POS)", z1)

print("=== Q5(2) ===")
m2 = [1, 3, 4, 5, 6, 7, 9, 11, 12, 13, 14, 15]
show("SOP", m2)
z2 = [i for i in range(16) if i not in m2]
show("F' (for POS)", z2)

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
