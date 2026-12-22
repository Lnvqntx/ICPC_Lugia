#!/usr/bin/env python3
"""Instance generator. Every instance is feasible: a hidden order P satisfies all
precedence edges, windows and the budget.
usage: gen.py SEED N FAMILY OUTFILE
families: loose, tight, gain, risk, dense, free, mixed
"""
import random, sys

def fmt(x):
    return f"{x:.3f}".rstrip("0").rstrip(".") if random.random() < 0.5 else f"{x:.3f}"

def cost_of(order, L0, O, pin, pout):
    ctx, c = L0, 0
    for a in order:
        c += pin[a] * ctx + pout[a] * O[a]
        ctx += O[a]
    return c

def main():
    seed, n, fam, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3], sys.argv[4]
    random.seed(seed)
    L0 = random.randint(1, 200000)
    Q = [0.0] + [round(random.uniform(0, 100), random.randint(0, 3)) for _ in range(n)]
    O = [0] + [random.randint(0, 50000) if random.random() < 0.7 else random.randint(0, 2000) for _ in range(n)]
    pin = [0] + [random.randint(1, 10000) for _ in range(n)]
    pout = [0] + [random.randint(1, 10000) for _ in range(n)]

    # hidden order
    P = list(range(1, n + 1))
    random.shuffle(P)
    if fam in ("tight", "mixed"):
        # near cost-optimal hidden order (Smith ratio) with a little noise
        P.sort(key=lambda a: O[a] / pin[a] * random.uniform(0.8, 1.25))

    # S and R matrices
    S = [[0.0] * (n + 1) for _ in range(n + 1)]
    R = [[0.0] * (n + 1) for _ in range(n + 1)]
    smax = {"gain": 30, "risk": 20}.get(fam, 100)
    rmax = {"risk": 1.0}.get(fam, random.choice([0.2, 0.5, 1.0]))
    for i in range(1, n + 1):
        for j in range(1, n + 1):
            if i != j:
                S[i][j] = round(random.uniform(0, smax), random.randint(0, 3))
                R[i][j] = round(random.uniform(0, rmax) * (random.random() ** (0.3 if fam == "risk" else 1.5)), 3)
    if fam in ("gain", "mixed"):
        # a hidden high-gain path, not necessarily equal to P
        H = list(range(1, n + 1)); random.shuffle(H)
        for k in range(n - 1):
            S[H[k]][H[k + 1]] = round(random.uniform(80, 100), random.randint(0, 3))
        for _ in range(n * 3):
            i, j = random.randint(1, n), random.randint(1, n)
            if i != j:
                S[i][j] = round(random.uniform(60, 100), 1)

    if fam in ("gainneedle", "chains"):
        for i in range(1, n + 1):
            for j in range(1, n + 1):
                if i != j:
                    S[i][j] = round(random.uniform(0, 70), 1)
                    R[i][j] = round(random.uniform(0, 1), 3)
        if fam == "gainneedle":
            for k in range(n - 1):
                S[P[k]][P[k + 1]] = round(random.uniform(85, 100), 1)
        else:
            k = 0
            while k < n - 1:
                L = random.randint(5, 40)
                for t in range(k, min(n - 1, k + L)):
                    S[P[t]][P[t + 1]] = round(random.uniform(85, 100), 1); R[P[t]][P[t + 1]] = round(random.uniform(0, 0.1), 3)
                k += L + 1
    if fam == "riskneedle":
        for i in range(1, n + 1):
            for j in range(1, n + 1):
                if i != j:
                    S[i][j] = round(random.uniform(0, 100), 1)
                    R[i][j] = round(random.uniform(0.85, 1.0), 3)
        for k in range(n - 1):
            R[P[k]][P[k + 1]] = round(random.uniform(0, 0.03), 3)
    if fam.startswith("needle"):
        # hidden feasible path P carries high gain / low risk; everything else is worse
        for i in range(1, n + 1):
            for j in range(1, n + 1):
                if i != j:
                    S[i][j] = round(random.uniform(0, 40), 1)
                    R[i][j] = round(random.uniform(0.3, 1.0), 3)
        for k in range(n - 1):
            S[P[k]][P[k + 1]] = round(random.uniform(90, 100), 1)
            R[P[k]][P[k + 1]] = round(random.uniform(0, 0.05), 3)
    if "sym" in sys.argv[5:] if len(sys.argv) > 5 else False:
        for i in range(1, n + 1):
            for j in range(i + 1, n + 1):
                S[j][i] = S[i][j]; R[j][i] = R[i][j]
    # precedence edges consistent with P
    posP = {a: k for k, a in enumerate(P)}
    target_m = {"dense": 5000, "needle_dense": 5000, "free": random.randint(0, 5), "tight": random.randint(0, n)}.get(
        fam, random.randint(0, min(5000, 3 * n)))
    target_m = min(target_m, n * (n - 1) // 2)
    edges = set()
    tries = 0
    while len(edges) < target_m and tries < target_m * 20:
        tries += 1
        i = random.randint(0, n - 1)
        span = random.randint(1, max(1, n // (4 if fam in ("dense", "needle_dense") else 2)))
        j = min(n - 1, i + span)
        if i == j:
            continue
        edges.add((P[i], P[j]))
    edges = list(edges)
    random.shuffle(edges)

    # windows containing the hidden position
    lr = []
    for a in range(1, n + 1):
        p = posP[a] + 1
        if fam == "free" or random.random() < 0.3:
            l, r = 1, n
        else:
            w = random.randint(0, max(1, n // (10 if fam in ("dense", "needle_dense") else 3)))
            l, r = max(1, p - random.randint(0, w)), min(n, p + random.randint(0, w))
        lr.append((l, r))

    base = cost_of(P, L0, O, pin, pout)
    if fam == "needle_free":
        edges = []; lr = [(1, n)] * n
    if fam == "tight":
        B = int(base * random.uniform(1.0, 1.05))
    elif fam == "loose" or fam == "free":
        B = int(base * random.uniform(2, 5))
    else:
        B = int(base * random.uniform(1.0, 1.6))
    B = max(B, base)
    B = min(B, 10 ** 15)
    assert base <= B <= 10 ** 15

    w = []
    w.append(f"{n} {L0} {B}")
    for a in range(1, n + 1):
        w.append(f"{fmt(Q[a])} {O[a]} {pin[a]} {pout[a]}")
    for M in (S, R):
        for i in range(1, n + 1):
            w.append(" ".join("0" if i == j else fmt(M[i][j]) for j in range(1, n + 1)))
    w.append(str(len(edges)))
    for u, v in edges:
        w.append(f"{u} {v}")
    for l, r in lr:
        w.append(f"{l} {r}")
    with open(out, "w") as f:
        f.write("\n".join(w) + "\n")
    # also write the hidden feasible order (for sanity checks)
    with open(out + ".hidden", "w") as f:
        f.write(" ".join(map(str, P)) + "\n")

if __name__ == "__main__":
    main()
