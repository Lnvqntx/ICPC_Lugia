# Lugia — ICPC 2026 Online Challenge 2 (powered by Huawei)

**Problem A: Multi-Agent Collaboration Routing** · Codeforces contest 2291 · solo entry as team *Lugia*

**Final result: 888.566 points · rank 3502/7341** (first submission: 867.097)

---

## The problem

An LLM agent platform has **N specialized agents** (planners, retrievers, coders, reviewers, judges, …). For one user request, every agent runs **exactly once**, and we choose the **order**. The order matters because:

- **Token cost:** each agent reads the original request *plus the outputs of every agent before it*. An agent with a long output placed early makes everyone after it more expensive.
- **Collaboration gain:** when agent `j` runs right after agent `i`, the pair earns a gain `S[i][j]`.
- **Error-propagation risk:** the same pair also adds a risk `R[i][j]`.

The order must satisfy hard rules, or the test scores 0:

1. **Precedence:** some agents must run before others (a DAG with up to 5,000 edges).
2. **Position windows:** each agent must sit inside an allowed range of positions `[l, r]`.
3. **Budget:** total token cost must not exceed `B`.

### Scoring

For a valid order:

```
Points = 100 · (Q + G) / U · e^(−Cost / B) · e^(−0.002 · E)
```

- `Q` = sum of agent capability scores (constant, so the order doesn't change it)
- `G` = total gain over consecutive pairs
- `E` = total risk over consecutive pairs
- `U = Q + 100·(N−1)` is an upper bound, so each test scores between 0 and 100

N is at most 500, the time limit is 5 seconds per test, and there are 25 preliminary tests and 100 final tests.

### Why it's hard

It combines three different problems in one:

| Part | What it really is |
|---|---|
| Gain and risk on consecutive pairs | A **directed travelling-salesman path** (asymmetric TSP) |
| Token cost | **Single-machine scheduling**; without constraints the best order is sorting by `output / input-price` (Smith's rule) |
| Precedence, windows, budget | Hard constraints that make many moves invalid |

The three pull in different directions, so the best order is a trade-off.

---

## Approach (final submission: `submit/v10_submit.cpp`)

The solver maximizes the **log of the score**, `ln(Q+G) − Cost/B − 0.002·E`, which turns the product into a sum that's easy to update.

### 1. Make the constraints easier to use
- **Window propagation:** if `u` must come before `v`, then `v` can't be earlier than `l_u + 1`, and `u` can't be later than `r_v − 1`. Pushing this through the precedence graph tightens every window.
- **Deadline-first (EDF) order:** at each position, place the available agent with the earliest deadline. With the tightened windows, this always produces an order that satisfies every window and precedence rule whenever one exists (the budget is handled later by the search).

### 2. Build a good starting order
- **Greedy path construction:** repeatedly pick the next agent with the best gain-minus-risk connection from the previous one.
- **Look-ahead safety check:** before accepting a pick, simulate EDF for the rest of the order, and only accept the pick if a valid completion still exists.
- **Smart path starts:** begin with agents that have no strong predecessor, the natural start of a path.
- **Randomized restarts** in the first ~0.1 s; the best start wins by the true objective.

### 3. Simulated annealing
Millions of small changes per second, each scored in **O(1)** using prefix sums of context length and input prices:

| Move | What it does |
|---|---|
| **Targeted move** | Put an agent right next to one of its 12 best partners (by gain and risk) |
| **Block swap** | Swap two adjacent stretches of the order (moves whole groups of agents) |
| **Insert** | Move one agent to another position |
| **Swap** | Exchange two agents |

Each move is checked for window and precedence validity before it's scored. While the order is over budget, a penalty pushes the search back inside it. The best valid order seen is always kept.

### 4. Timing
- Stops on **4.3 s of CPU time** (what Codeforces measures), with a hard **4.7 s wall-clock cap**.
- On a busy judge this gives more search time than a wall-clock limit would.

---

## Results

### Codeforces submissions

| Version | Preliminary score | What changed |
|---|---|---|
| v1 | 867.097 | Deadline-first start + basic annealing (insert/swap) |
| v9 | 888.212 | Targeted partner moves, block swaps, greedy start with look-ahead, tuning |
| v11 | 887.331 | Diversified starting orders; slightly worse on the real tests |
| **v10 (final)** | **888.566** | v9's search + CPU-time limit · **rank 3502** |

The leaders finished at about 915.4, with thousands of entries packed around 888.

### Local testing
- Official scorer compiled locally; both official examples reproduce exactly (14.0714859 and 0.18363).
- **48 generated tests** across 8 families: loose budget, tight budget, gain-heavy, risk-heavy, dense constraints, unconstrained, mixed, and hidden-path.
- **24 fresh tests** never used for tuning, to check for overfitting.
- **8 edge cases**: N=1, N=2, a forced precedence chain, fixed positions, budget exactly at the minimum, all-zero matrices, star-shaped precedence, width-1 windows.
- Every change was kept only if it won on **several random seeds**, with **zero invalid outputs**.

---

## What worked and what didn't

**Worked**
- Moves aimed at specific partners (put an agent next to its best match): about +10 points locally.
- Greedy start with a validity look-ahead: it recovers hidden high-gain paths that plain annealing misses.
- Longer block swaps and tuned temperatures: a steady +2–3 points.

**Didn't (all logged in `PROGRESS.md` and `experiments/`)**
- Beam-search starting order, segment reversal (2-opt), reheating cycles, a final quench phase.
- Chain-detection starts and whole-chain moves for "hidden chain" tests.
- Diversified starting orders (v11): helped on one synthetic family but cost search time on the real tests.

**The gap to the top**

Runs 10× longer gained only 0.3–1%, and the solver matched the known optimum on every synthetic structure tried. The 888 → 915 jump therefore looks like a structural idea about the real test generator that this solver never found, not a matter of search effort.

---

## Running it

```bash
# compile the official scorer and the solver
g++ -O2 -std=c++17 scorer/local_scorer.cpp -o local_scorer
g++ -O2 -std=c++20 submit/v10_submit.cpp -o solver

# generate the 48 local tests, then run one
./make_tests.sh
./solver < tests/t48_needle_500.txt > out.txt
./local_scorer tests/t48_needle_500.txt out.txt

# evaluate a version on all tests (2 in parallel); run2.sh averages two seeds
./run.sh submit/v10_submit.cpp v10
./run2.sh submit/v10_submit.cpp v10
```

## Repository layout

| Path | Contents |
|---|---|
| `BEST.cpp` | The final submitted solution (same as `submit/v10_submit.cpp`) |
| `submit/` | Every submitted or candidate version, v1 to v11 |
| `sol*.cpp` | Development versions with tunable parameters |
| `scorer/local_scorer.cpp` | Official local scorer from the contest |
| `gen.py`, `gen_typed.py` | Test generators (8+ instance families, hidden-path variants, typed agents) |
| `make_tests.sh`, `run.sh`, `run2.sh` | Build the test set; evaluate a version (one or two seeds) |
| `tests_edge/` and other `tests_*` | Edge cases and special test families |
| `experiments/` | Result logs (`results.log`, `results2.log`) and rejected variants |
| `PROGRESS.md` | Full log: every version, score, experiment and decision |

## Lessons
- **Start early.** The contest ran from December 8, but work began the night before it ended.
- **Submit often.** Each submission returns per-test scores, the only real signal about the hidden tests.
- **Make sure the last submission is a version you trust.** Only the last positive submission counts.
