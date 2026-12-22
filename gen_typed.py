#!/usr/bin/env python3
"""Typed-agent family: each agent has a role; S/R mostly depend on (role_i, role_j) plus noise.
usage: gen_typed.py SEED N OUTFILE [cons]   cons in {none, mid, tight}"""
import random, sys
seed, n, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
cons = sys.argv[4] if len(sys.argv) > 4 else "mid"
random.seed(seed)
T = random.randint(4, 8)
typ = [0] + [random.randrange(T) for _ in range(n)]
baseS = [[random.choice([random.uniform(0, 30), random.uniform(60, 100)]) for _ in range(T)] for _ in range(T)]
baseR = [[random.uniform(0, 1) ** 2 for _ in range(T)] for _ in range(T)]
noiseS = random.choice([3, 8, 15]); noiseR = random.choice([0.02, 0.05, 0.1])
L0 = random.randint(1, 200000)
tO = [random.randint(0, 50000) for _ in range(T)]
tpin = [random.randint(1, 10000) for _ in range(T)]
Q = [0.0] + [round(random.uniform(0, 100), random.randint(0, 3)) for _ in range(n)]
O = [0] + [max(0, min(50000, int(tO[typ[i]] * random.uniform(0.7, 1.3)))) for i in range(1, n + 1)]
pin = [0] + [max(1, min(10000, int(tpin[typ[i]] * random.uniform(0.7, 1.3)))) for i in range(1, n + 1)]
pout = [0] + [random.randint(1, 10000) for _ in range(n)]
def cl(x, a, b): return max(a, min(b, x))
S = [[0.0] * (n + 1) for _ in range(n + 1)]; R = [[0.0] * (n + 1) for _ in range(n + 1)]
for i in range(1, n + 1):
    for j in range(1, n + 1):
        if i != j:
            S[i][j] = round(cl(baseS[typ[i]][typ[j]] + random.gauss(0, noiseS), 0, 100), random.randint(0, 3))
            R[i][j] = round(cl(baseR[typ[i]][typ[j]] + random.gauss(0, noiseR), 0, 1), 3)
P = list(range(1, n + 1)); random.shuffle(P)
P.sort(key=lambda a: O[a] / pin[a] * random.uniform(0.5, 2.0))
posP = {a: k for k, a in enumerate(P)}
m = {"none": 0, "mid": random.randint(n // 2, 2 * n), "tight": min(5000, 6 * n)}[cons]
edges = set(); tries = 0
while len(edges) < m and tries < m * 20:
    tries += 1; i = random.randint(0, n - 2); j = min(n - 1, i + random.randint(1, max(1, n // 3)))
    edges.add((P[i], P[j]))
lr = []
for a in range(1, n + 1):
    p = posP[a] + 1
    if cons == "none" or random.random() < 0.4: lr.append((1, n))
    else:
        w = random.randint(0, n // (8 if cons == "tight" else 3)); lr.append((max(1, p - random.randint(0, w)), min(n, p + random.randint(0, w))))
ctx, c = L0, 0
for a in P: c += pin[a] * ctx + pout[a] * O[a]; ctx += O[a]
B = int(c * random.uniform(1.0, 1.5))
def f(x): return f"{x:.3f}".rstrip("0").rstrip(".")
w = [f"{n} {L0} {B}"] + [f"{f(Q[a])} {O[a]} {pin[a]} {pout[a]}" for a in range(1, n + 1)]
for M in (S, R):
    for i in range(1, n + 1): w.append(" ".join("0" if i == j else f(M[i][j]) for j in range(1, n + 1)))
w.append(str(len(edges))); w += [f"{u} {v}" for u, v in edges]; w += [f"{l} {r}" for l, r in lr]
open(out, "w").write("\n".join(w) + "\n")
open(out + ".hidden", "w").write(" ".join(map(str, P)) + "\n")
