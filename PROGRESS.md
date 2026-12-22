# ICPC 2026 Online Challenge 2 (Huawei) — Problem A progress log
Contest ends ~16:28 IST, Dec 22. Only the LAST positive submission counts.

## Submitted to Codeforces
| Version | CF preliminary (25 tests) | Notes |
|---|---|---|
| v1 | 867.097 | Submitted 00:51 IST. Max time 4234 ms (limit 5000). Leader ~915.4 |
| v9 | **888.212** | Submitted ~07:57 IST. +21.1 vs v1; better on 23/25 tests. Test #11 used only 2093 ms CPU (busy judge). |
| v11 | 887.331 | Submitted ~15:40 IST, judged ~16:10. Lower than v9: the extra 0.3 s of diversified starts cost search time and the real tests evidently have little hidden low-risk-path structure. |
| **v10 (final)** | **888.566** | Submitted 16:27 IST (~3 min before the end) to replace v11. Final standing: **rank 3502**. |

## Local results (42 generated tests, `./run.sh <file>`)
| Version | Local total | Invalid | Notes |
|---|---|---|---|
| v1 | 1866.63 (42 tests) / 2110.88 (48 tests) | 0 | EDF construction + SA (insert/swap), 4.3s. Official examples match. |
| v2 (sol2) | 2122.27 (48) | 0 | + targeted candidate-list moves (best successor/predecessor), block swaps |
| v2 (sol3) | 2124.06 (48) | 0 | + greedy path construction with EDF feasibility look-ahead |

| v3 (sol4) | 2126.86 avg of 2 seeds (48) | 0 | + targeted segment moves. At 4.3s: v3 2126.64 vs v2 2124.00 (2-seed avg) |

| v4 (sol5) | 2126.34 avg2 at 4.3s (48) | 0 | Greedy start picks path starts (agents without a strong predecessor) + many randomized restarts in 0.1s. Same as v3 on the main suite (within noise), but +2.0 on 6 fresh hidden-path tests (tests_n2): recovers the hidden optimal path exactly (499/499 edges at N=500), where v3 missed ~12 edges (about -1 point per test). |

| v5 (sol6) | 2126.15 avg2 at 4.3s | 0 | Interleaved float gain/risk matrix: +25% iterations on unconstrained tests; score equal to v4 within noise. |
| v6 (sol7) | **2128.24 avg2 at 4.3s** | 0 | sol6 + tuned end temperature (T1M 0.0005 -> 0.007). +1.9 vs v4 at 4.3s. Final quench phase tested: worse (-1.3), left off. Hidden-path tests: still exact (237.67 vs hidden 237.66). |

| v7 (sol7 retuned) | **2129.25 avg of 3 seeds at 4.3s** | 0 | Start temperature 0.5 -> 0.25, end 0.007 -> 0.008. Beats v6 on all 3 seeds (v6 avg3 2128.32). |

| v8 (sol7, longer moves) | **2131.33 avg of 3 seeds at 4.3s** | 0 | Block-swap length 4 -> 20, local insert/swap window 8 -> 20. Beats v7 on all 3 seeds (+2.1). Fresh tests 1058.39 (v7 1057.33). Hidden-path tests 237.85 (at/above hidden 237.66). |

| v9 (sol7, KCAND 12) | **2132.52 avg of 3 seeds at 4.3s** | 0 | Candidate list 8 -> 12 best partners per agent. Beats v8 on all 3 seeds (+1.2). Fresh 1058.91 (v8 1058.39). Hidden-path 237.93. |

| v10 (v9 + CPU-time limit) | same as v9 locally | 0 | Stops on 4.3 s of CPU time (what Codeforces measures) with a hard 4.7 s wall-clock cap, instead of 4.3 s wall. Gains search time only on a busy judge (e.g. test #11 got just 2.1 s CPU). Windows build checked with MinGW (caught and fixed a windows.h compile error). Under 2x CPU contention: wall stops at 4.65 s, output valid. Note: local machine speed drifted this morning (v9 2132.57 -> 2130.43), so compare versions only when run at the same time. |

| v11 (v10 + diversified starts/partners) | equal to v10 on main suite (2130.80 vs 2130.78, same-time run) | 0 | Greedy restarts use random gain/risk weights (0.3 s); partner lists = union of balanced, gain-heavy and risk-heavy top partners. New "risk needle" family (hidden zero-risk path, random gain): v10 missed 30-50 hidden edges (-1.4%), v11 recovers them exactly (+1.5 on 3 tests). Typed tests +0.1, other hidden-path sets equal. All edge cases valid, Windows build OK. |

Same-time check at 12:40: v11 vs v9 on main suite, 2 seeds: 2130.74 vs 2130.96 and 2129.69 vs 2130.71 (v11 about -0.6 on average, near noise level); v11 is +1.5 on hidden low-risk-path tests. Cheaper restarts (0.15 s, sol17) lose the r2 fix -> rejected.

Robustness: v9 run with 5 different seeds on all 48 tests: 0 invalid every time, max 4.26s (totals 2130.3-2132.7).

**Fresh-test check (24 new tests, never used for tuning, tests_fresh/):** v7 1057.33 vs v1 1047.92 (+9.4, all 24 valid). Better on 7 of 8 families; dense equal (-0.08 total).
Rejected after testing: precedence-aware insert targets (sol8), move-mix changes, final quench phase, far-jump frequency 3/20, reheating cycles 2/3 (sol9), segment length 15, block length 40, candidate list 16, move mix 40/20/25 on v9, second-block length 30, end temperature 0.006/0.011 on v9 — all within noise or worse. v9 settings look like a local optimum.
Morning diagnostics (why is CF 27 pts below the leaders?): 40s runs only +0.3-1%; running at 1.4s only -0.33%; 5-seed spread per test <= 1.2%; exact optimum found on cost-only instances; hidden paths recovered on dense-constraint and typed-agent tests. Beam-search start (sol11): better start on unconstrained tests but no gain after SA, dies on constrained ones (rejected). Also tried: cost-optimal (Smith) start on budget-tight tests (no gain); symmetric gain/risk matrices + segment-reversal move (sol12: +0.03..+0.3 on symmetric tests, -0.5 on main suite, rejected). Late-morning: new "hidden chains" family (many short strong chains, random gain/risk elsewhere): v11 is 1-2% below the planted order there, and search started FROM the planted order cannot improve it -> it is a separate deep basin (fits the 888 vs 915 two-plateau picture in the standings). Tried: longer block moves (+0.2/test), greedy-edge fragments + regret in greedy start, whole-run (fragment) moves, fragment-following start ordered by window centers. Each helps a few tenths on some seeds but nothing consistent; not adopted. Gain-needle with random risk: v11 already far above the planted order. Conclusion: the remaining gap comes from a structure of the real tests that my generators don't reproduce; needs CF per-test feedback.

Edge-case stress tests (tests_edge: N=1, N=2, forced chain, fixed positions, budget = exact minimum, all zeros, star precedence, width-1 windows): all valid, max 4.26s.
Tuning tried with no gain beyond noise (±1): start/end temperature, candidate list size 4/16, move mixes, segment length 12, O3 pragma.

Note: tests t43-t48 = new "hidden path" family (high gain / low risk path hidden under constraints). v1 lost ~5 pts at N=500 there; v2 is within ~0.3.

**BEST.cpp = v10** (`submit/v10_submit.cpp`), the final submission: 888.566, rank 3502 (submit only if a newer BEST beats the last submitted one)

## (Archived) Morning: how to submit
1. Open `submit/v11_submit.cpp` (same as `BEST.cpp`).
2. Codeforces -> Problem A -> Language **GNU G++20 13.2 (64 bit, winlibs)** -> choose the file -> Submit.
3. It replaces v1 (867.097) only if its result is positive, which it always should be. Compare its preliminary score with 867.097.

## Final result and lessons
- Final: **888.566 (rank 3502)**, up from 867.097 with v1. Leaders ~915.4; a tight crowd of thousands sits at ~888.
- The 888 vs 915 split looks like a structural idea the top group found; local tuning could not close it.
- Lessons: the contest ran from Dec 8 but work started the night before the end. Start early, submit often (each submission gives per-test scores, the best signal about the real tests), and keep the safest version as the last submission.
