# Lugia — ICPC 2026 Online Challenge 2 (Huawei), Problem A: Multi-Agent Collaboration Routing

Optimization problem: order N <= 500 agents to maximize
`100 * (Q+G)/U * exp(-Cost/B) * exp(-0.002*E)` under precedence, position-window and budget constraints.

**Final result: 888.566 points, rank 3502** (v1: 867.097).

## Approach (final submission `submit/v10_submit.cpp`, also `BEST.cpp`)
- Propagate position windows through the precedence graph; build a valid start with deadline-first (EDF) order.
- Greedy path construction with an EDF feasibility look-ahead, randomized restarts, starting from agents without a strong predecessor.
- Simulated annealing on `ln(Q+G) - Cost/B - 0.002*E` with O(1) deltas (prefix sums for cost):
  targeted moves (put an agent next to its best partners), block swaps, inserts and swaps.
- Stops on 4.3 s of CPU time with a 4.7 s wall-clock cap.

## Files
- `submit/` — every submitted / candidate version (v1 ... v11)
- `PROGRESS.md` — full log: versions, local and Codeforces scores, experiments (kept and rejected), lessons
- `scorer/local_scorer.cpp` — official local scorer
- `gen.py`, `gen_typed.py`, `make_tests.sh` — test generators; `run.sh`, `run2.sh` — evaluation scripts
- `experiments/` — results logs and rejected variants
