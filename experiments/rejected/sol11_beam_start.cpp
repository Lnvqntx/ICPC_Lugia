#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <time.h>
#endif
// ICPC 2026 Online Challenge 2 - Problem A: Multi-Agent Collaboration Routing
// Approach: feasible EDF construction (with propagated windows) + simulated annealing
// on F = ln(Q+G) - Cost/B - 0.002*E, with a budget penalty while infeasible.
#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

#ifndef TL
#define TL 4.3
#endif
#ifndef T0M
#define T0M 0.25
#endif
#ifndef T1M
#define T1M 0.008
#endif
#ifndef PINS
#define PINS 15
#endif
#ifndef PBLK
#define PBLK 20
#endif
#ifndef BLX
#define BLX 20
#endif
#ifndef BLY
#define BLY 20
#endif
#ifndef PTGT
#define PTGT 50
#endif
#ifndef KCAND
#define KCAND 12
#endif
#ifndef BEAM
#define BEAM 1
#endif
#ifndef BEAMW
#define BEAMW 20
#endif
#ifndef BEAM_T
#define BEAM_T 1.2
#endif
#ifndef GREEDY
#define GREEDY 1
#endif
#ifndef GREEDY_REPS
#define GREEDY_REPS 1000
#endif
#ifndef TGTR
#define TGTR 4
#endif
#ifndef BLT
#define BLT 6
#endif
#ifndef GREEDY_T
#define GREEDY_T 0.1
#endif
#ifndef NOISEA
#define NOISEA 0.0005
#endif
#ifndef QSTART
#define QSTART 1.01
#endif
#ifndef QTEMP
#define QTEMP 0.05
#endif
#ifndef FARP
#define FARP 8
#endif
#ifndef WIN
#define WIN 20
#endif
static const double TIME_LIMIT = TL;  // seconds of total wall time
#ifndef TLW
#define TLW 4.7   // hard wall-clock cap (seconds)
#endif
static chrono::steady_clock::time_point T_START;
static double CPU_START = 0;
static inline double cpuNow() {
#ifdef _WIN32
    FILETIME c, e, k, u;
    GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u);
    ULARGE_INTEGER kk, uu; kk.LowPart = k.dwLowDateTime; kk.HighPart = k.dwHighDateTime;
    uu.LowPart = u.dwLowDateTime; uu.HighPart = u.dwHighDateTime;
    return (double)(kk.QuadPart + uu.QuadPart) * 1e-7;
#else
    timespec ts; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
#endif
}
// "elapsed" in units of the CPU budget: reaches TIME_LIMIT when either CPU time hits TIME_LIMIT
// or wall time hits TLW, whichever comes first.
static inline double elapsed() {
    double wall = chrono::duration<double>(chrono::steady_clock::now() - T_START).count();
    double cpu = cpuNow() - CPU_START;
    return max(cpu, wall * (TIME_LIMIT / TLW));
}

// ---------- fast input ----------
static char* ibuf; static size_t ilen, ipos;
static void readAll() {
    size_t cap = 1 << 24; ibuf = (char*)malloc(cap); ilen = 0;
    while (true) {
        if (ilen == cap) { cap *= 2; ibuf = (char*)realloc(ibuf, cap); }
        size_t r = fread(ibuf + ilen, 1, cap - ilen, stdin);
        if (r == 0) break;
        ilen += r;
    }
    ipos = 0;
}
static inline void skipWs() { while (ipos < ilen && (unsigned char)ibuf[ipos] <= ' ') ipos++; }
static inline ll readInt() {
    skipWs(); ll v = 0; bool neg = false;
    if (ipos < ilen && ibuf[ipos] == '-') { neg = true; ipos++; }
    while (ipos < ilen && ibuf[ipos] >= '0' && ibuf[ipos] <= '9') v = v * 10 + (ibuf[ipos++] - '0');
    return neg ? -v : v;
}
static inline double readReal() {
    skipWs(); ll ip = 0;
    while (ipos < ilen && ibuf[ipos] >= '0' && ibuf[ipos] <= '9') ip = ip * 10 + (ibuf[ipos++] - '0');
    double v = (double)ip;
    if (ipos < ilen && ibuf[ipos] == '.') {
        ipos++; double sc = 0.1;
        while (ipos < ilen && ibuf[ipos] >= '0' && ibuf[ipos] <= '9') { v += (ibuf[ipos++] - '0') * sc; sc *= 0.1; }
    }
    return v;
}

// ---------- rng ----------
#ifndef SEED
#define SEED 88172645463325252ULL
#endif
static uint64_t rs = SEED;
static inline uint64_t rnd() { rs ^= rs << 7; rs ^= rs >> 9; return rs; }
static inline int rndInt(int n) { return (int)(rnd() % (uint64_t)n); }
static inline double rnd01() { return (rnd() >> 11) * (1.0 / 9007199254740992.0); }

// ---------- problem data ----------
int N; ll L0, B;
vector<double> Qv; vector<ll> O, PIN, POUT;
struct SR { float s, r; };
vector<SR> W;  // (N+1)*(N+1), row-major, interleaved gain/risk
vector<vector<int>> preds, succs;
vector<int> Lw, Rw;   // propagated windows
double Qsum;
static inline double Sg(int i, int j) { return W[(size_t)i * (N + 1) + j].s; }
static inline double Rk(int i, int j) { return W[(size_t)i * (N + 1) + j].r; }

// ---------- state ----------
vector<int> ord, pos;  // ord[1..N], pos[agent]
vector<ll> T, PP;      // T[k]: context before position k (T[1]=L0, size N+2); PP[k]=sum pin of pos 1..k
ll curCost; double curG, curE;
const double PEN = 20.0;

static inline double objective(double G, double E, ll C) {
    double qg = Qsum + G; if (qg < 1e-12) qg = 1e-12;
    double f = log(qg) - (double)C / (double)B - 0.002 * E;
    if (C > B) f -= PEN * ((double)(C - B) / (double)B) + 1.0;
    return f;
}

void rebuild(int lo, int hi) {
    for (int k = lo; k <= hi; k++) {
        pos[ord[k]] = k;
        T[k + 1] = T[k] + O[ord[k]];
        PP[k] = PP[k - 1] + PIN[ord[k]];
    }
}
void fullEval() {
    T[1] = L0; PP[0] = 0;
    rebuild(1, N);
    curCost = 0; curG = 0; curE = 0;
    for (int k = 1; k <= N; k++) {
        curCost += PIN[ord[k]] * T[k] + POUT[ord[k]] * O[ord[k]];
        if (k < N) { curG += Sg(ord[k], ord[k + 1]); curE += Rk(ord[k], ord[k + 1]); }
    }
}
static inline int maxPredPos(int x) { int m = 0; for (int u : preds[x]) m = max(m, pos[u]); return m; }
static inline int minSuccPos(int x) { int m = N + 1; for (int v : succs[x]) m = min(m, pos[v]); return m; }

int main() {
    T_START = chrono::steady_clock::now(); CPU_START = cpuNow();
    readAll();
    N = (int)readInt(); L0 = readInt(); B = readInt();
    Qv.assign(N + 1, 0); O.assign(N + 1, 0); PIN.assign(N + 1, 0); POUT.assign(N + 1, 0);
    Qsum = 0;
    for (int i = 1; i <= N; i++) { Qv[i] = readReal(); O[i] = readInt(); PIN[i] = readInt(); POUT[i] = readInt(); Qsum += Qv[i]; }
    W.assign((size_t)(N + 1) * (N + 1), SR{0, 0});
    for (int i = 1; i <= N; i++) for (int j = 1; j <= N; j++) W[(size_t)i * (N + 1) + j].s = (float)readReal();
    for (int i = 1; i <= N; i++) for (int j = 1; j <= N; j++) W[(size_t)i * (N + 1) + j].r = (float)readReal();
    int M = (int)readInt();
    preds.assign(N + 1, {}); succs.assign(N + 1, {});
    vector<int> indeg(N + 1, 0);
    for (int e = 0; e < M; e++) { int u = (int)readInt(), v = (int)readInt(); succs[u].push_back(v); preds[v].push_back(u); indeg[v]++; }
    Lw.assign(N + 1, 1); Rw.assign(N + 1, N);
    for (int i = 1; i <= N; i++) { Lw[i] = (int)readInt(); Rw[i] = (int)readInt(); }

    // topological order, propagate windows
    vector<int> topo; topo.reserve(N);
    { vector<int> d = indeg; for (int i = 1; i <= N; i++) if (!d[i]) topo.push_back(i);
      for (size_t h = 0; h < topo.size(); h++) for (int v : succs[topo[h]]) if (--d[v] == 0) topo.push_back(v); }
    for (int u : topo) for (int v : succs[u]) Lw[v] = max(Lw[v], Lw[u] + 1);
    for (int h = (int)topo.size() - 1; h >= 0; h--) { int u = topo[h]; for (int v : succs[u]) Rw[u] = min(Rw[u], Rw[v] - 1); }

    // EDF construction: at position k pick an available agent (all preds placed, Lw<=k) with smallest Rw;
    // ties broken by cost ratio O/pin (cheaper-first).
    ord.assign(N + 2, 0); pos.assign(N + 1, 0); T.assign(N + 2, 0); PP.assign(N + 2, 0);
    {
        vector<int> d = indeg;
        vector<char> placed(N + 1, 0);
        // released candidates by Lw
        vector<vector<int>> byL(N + 2);
        vector<char> ready(N + 1, 0);  // all preds placed
        for (int i = 1; i <= N; i++) if (!d[i]) ready[i] = 1;
        auto key = [&](int a) { return make_pair(Rw[a], (double)O[a] / (double)PIN[a]); };
        auto cmp = [&](int a, int b) { return key(a) > key(b); };
        priority_queue<int, vector<int>, decltype(cmp)> pq(cmp);
        vector<char> inq(N + 1, 0);
        for (int k = 1; k <= N; k++) {
            for (int i = 1; i <= N; i++) if (!placed[i] && !inq[i] && ready[i] && Lw[i] <= k) { pq.push(i); inq[i] = 1; }
            int a;
            if (pq.empty()) {  // should not happen for valid inputs; fall back to any ready agent
                a = -1; for (int i = 1; i <= N; i++) if (!placed[i] && ready[i]) { a = i; break; }
                if (a < 0) for (int i = 1; i <= N; i++) if (!placed[i]) { a = i; break; }
            } else { a = pq.top(); pq.pop(); }
            ord[k] = a; placed[a] = 1;
            for (int v : succs[a]) if (--d[v] == 0) ready[v] = 1;
        }
    }
    fullEval();
#if GREEDY
    {
        // ---- greedy construction with EDF feasibility look-ahead ----
        double scale = Qsum + 50.0 * (N - 1); if (scale < 1) scale = 1;
        auto edgeVal = [&](int i, int j) { return Sg(i, j) / scale - 0.002 * Rk(i, j); };
        vector<int> dS(N + 1), d2(N + 1);
        vector<char> placedS(N + 1), placed2(N + 1);
        vector<vector<int>> bucket(N + 2);
        // EDF simulation from position k0 with remaining-indegree d2 and placed2 (modified in place)
        auto simEDF = [&](int k0) -> bool {
            for (int k = 0; k <= N + 1; k++) bucket[k].clear();
            priority_queue<pair<int,int>, vector<pair<int,int>>, greater<pair<int,int>>> pq;
            for (int i = 1; i <= N; i++) if (!placed2[i] && d2[i] == 0) { if (Lw[i] <= k0) pq.push({Rw[i], i}); else bucket[Lw[i]].push_back(i); }
            for (int k = k0; k <= N; k++) {
                for (int i : bucket[k]) pq.push({Rw[i], i});
                if (pq.empty()) return false;
                auto [r, a] = pq.top(); pq.pop();
                if (r < k) return false;
                placed2[a] = 1;
                for (int v : succs[a]) if (--d2[v] == 0) { if (Lw[v] <= k + 1) pq.push({Rw[v], v}); else bucket[Lw[v]].push_back(v); }
            }
            return true;
        };
        vector<double> bestIn(N + 1, -1e18);
        for (int i = 1; i <= N; i++) for (int j = 1; j <= N; j++) if (j != i) bestIn[i] = max(bestIn[i], edgeVal(j, i));
        auto build = [&](double noise, vector<int>& res) -> bool {
            for (int i = 1; i <= N; i++) { dS[i] = indeg[i]; placedS[i] = 0; }
            res.assign(N + 2, 0);
            int prev = 0;
            vector<pair<double,int>> cand;
            for (int k = 1; k <= N; k++) {
                cand.clear();
                int edfPick = -1, edfR = INT_MAX;
                for (int i = 1; i <= N; i++) if (!placedS[i] && dS[i] == 0 && Lw[i] <= k) {
                    double v = (prev ? edgeVal(prev, i) : -bestIn[i]) + noise * rnd01() * NOISEA;
                    cand.push_back({-v, i});
                    if (Rw[i] < edfR) { edfR = Rw[i]; edfPick = i; }
                }
                if (edfPick < 0) return false;
                sort(cand.begin(), cand.end());
                int chosen = -1;
                int tries = min((int)cand.size(), 4);
                for (int t = 0; t < tries && chosen < 0; t++) {
                    int c = cand[t].second;
                    if (Rw[c] < k) continue;
                    d2 = dS; placed2 = placedS; placed2[c] = 1;
                    for (int v : succs[c]) d2[v]--;
                    if (simEDF(k + 1)) chosen = c;
                }
                if (chosen < 0) chosen = edfPick;
                res[k] = chosen; placedS[chosen] = 1;
                for (int v : succs[chosen]) dS[v]--;
                prev = chosen;
            }
            return true;
        };
        vector<int> saveOrd = ord; double saveF = objective(curG, curE, curCost);
        vector<int> res;
        double bestStartF = saveF; vector<int> bestStart = ord;
        double EDGE_AVG = 0, RISK_AVG = 0;
        { double sa = 0, ra = 0; int c = 0;
          for (int i = 1; i <= N; i++) for (int j = 1; j <= N; j += 7) if (i != j) { sa += Sg(i, j); ra += Rk(i, j); c++; }
          if (c) { EDGE_AVG = sa / c; RISK_AVG = ra / c; } }
        for (int rep = 0; rep < GREEDY_REPS && elapsed() < GREEDY_T; rep++) {
            if (!build(rep == 0 ? 0.0 : 1.0, res)) continue;
            ord = res; fullEval();
            // validate windows/precedence of the constructed order
            bool ok = true;
            for (int k = 1; k <= N && ok; k++) if (k < Lw[ord[k]] || k > Rw[ord[k]]) ok = false;
            for (int u = 1; u <= N && ok; u++) for (int v : succs[u]) if (pos[u] >= pos[v]) { ok = false; break; }
            if (!ok) continue;
            double f = objective(curG, curE, curCost);
            if (f > bestStartF) { bestStartF = f; bestStart = ord; }
        }
#if BEAM
        // ---- beam search construction on the full objective ----
        if (elapsed() < BEAM_T) {
            struct St { int par, last, k; ll T, C, pinRem; double G, E, est; };
            const int W = BEAMW;
            const int WORDS = (N + 64) / 64;
            vector<St> cur, nxt; vector<uint64_t> curBits, nxtBits;
            vector<vector<int>> layers;   // layers[k] = agents chosen per state (for backtracking)
            vector<vector<int>> parents;
            ll pinAll = 0; for (int i = 1; i <= N; i++) pinAll += PIN[i];
            cur.push_back({-1, 0, 0, L0, 0, pinAll, 0, 0, 0});
            curBits.assign(WORDS, 0);
            bool dead = false;
            vector<tuple<double,int,int>> cand;  // est, state, agent
            for (int k = 1; k <= N && !dead; k++) {
                if (elapsed() > BEAM_T) { dead = true; break; }
                cand.clear();
                for (int si = 0; si < (int)cur.size(); si++) {
                    const uint64_t* bits = &curBits[(size_t)si * WORDS];
                    auto placedB = [&](int a) { return (bits[a >> 6] >> (a & 63)) & 1ULL; };
                    // forced agent: unplaced with Rw == k
                    int forced = -1; bool bad = false;
                    for (int i = 1; i <= N; i++) if (!placedB(i) && Rw[i] <= k) { if (Rw[i] < k || forced >= 0) { bad = true; break; } forced = i; }
                    if (bad) continue;
                    const St& st = cur[si];
                    for (int i = 1; i <= N; i++) {
                        if (placedB(i) || Lw[i] > k) continue;
                        if (forced >= 0 && i != forced) continue;
                        bool ok = true; for (int u : preds[i]) if (!placedB(u)) { ok = false; break; }
                        if (!ok) continue;
                        double G = st.G, E = st.E;
                        if (st.last) { G += Sg(st.last, i); E += Rk(st.last, i); }
                        ll C = st.C + PIN[i] * st.T + POUT[i] * O[i];
                        ll T2 = st.T + O[i];
                        ll pinRem = st.pinRem - PIN[i];
                        // estimate: remaining agents pay at least pin*T2; remaining edges assumed average
                        double Cest = (double)C + (double)pinRem * (double)T2;
                        double qg = Qsum + G + (double)(N - k) * EDGE_AVG; if (qg < 1e-9) qg = 1e-9;
                        double est = log(qg) - Cest / (double)B - 0.002 * (E + (N - k) * RISK_AVG);
                        if (Cest > (double)B * 1.0000001) est -= 10.0 * (Cest - B) / B + 1.0;
                        cand.push_back({-est, si, i});
                    }
                }
                if (cand.empty()) { dead = true; break; }
                sort(cand.begin(), cand.end());
                nxt.clear(); nxtBits.clear();
                vector<int> chosen, par;
                int accepted = 0, checked = 0;
                for (int c = 0; c < (int)cand.size() && accepted < W && checked < 4 * W; c++) {
                    auto [ne, si, i] = cand[c];
                    // feasibility look-ahead: EDF from the new state
                    checked++;
                    {
                        const uint64_t* bits = &curBits[(size_t)si * WORDS];
                        for (int a = 1; a <= N; a++) { placed2[a] = (bits[a >> 6] >> (a & 63)) & 1ULL; }
                        placed2[i] = 1;
                        for (int a = 1; a <= N; a++) { int d = 0; if (!placed2[a]) for (int u : preds[a]) if (!placed2[u]) d++; d2[a] = d; }
                        if (!simEDF(k + 1)) continue;
                    }
                    accepted++;
                    const St& st = cur[si];
                    St ns = st;
                    if (st.last) { ns.G += Sg(st.last, i); ns.E += Rk(st.last, i); }
                    ns.C = st.C + PIN[i] * st.T + POUT[i] * O[i];
                    ns.T = st.T + O[i]; ns.pinRem = st.pinRem - PIN[i]; ns.last = i; ns.k = k; ns.est = -ne;
                    nxt.push_back(ns);
                    size_t off = nxtBits.size(); nxtBits.resize(off + WORDS);
                    for (int w = 0; w < WORDS; w++) nxtBits[off + w] = curBits[(size_t)si * WORDS + w];
                    nxtBits[off + (i >> 6)] |= 1ULL << (i & 63);
                    chosen.push_back(i); par.push_back(si);
                }
                if (nxt.empty()) { dead = true; break; }
                layers.push_back(chosen); parents.push_back(par);
                swap(cur, nxt); swap(curBits, nxtBits);
            }
            if (!dead && !cur.empty()) {
                // pick best complete state by true objective, backtrack
                int bi = 0; double bf = -1e18;
                for (int si = 0; si < (int)cur.size(); si++) {
                    double f = objective(cur[si].G, cur[si].E, cur[si].C);
                    if (f > bf) { bf = f; bi = si; }
                }
                vector<int> res(N + 2, 0);
                int si = bi;
                for (int k = N; k >= 1; k--) { res[k] = layers[k - 1][si]; si = parents[k - 1][si]; }
                // validate
                vector<int> p2(N + 1, 0); bool ok = true;
                for (int k = 1; k <= N; k++) { if (res[k] < 1 || p2[res[k]]) { ok = false; break; } p2[res[k]] = k; if (k < Lw[res[k]] || k > Rw[res[k]]) ok = false; }
                if (ok) for (int u = 1; u <= N && ok; u++) for (int v : succs[u]) if (p2[u] >= p2[v]) { ok = false; break; }
                if (ok) {
                    ord = res; fullEval();
                    double f = objective(curG, curE, curCost);
                    fprintf(stderr, "beam F=%.6f greedy F=%.6f\n", f, bestStartF);
                    if (f > bestStartF) { bestStartF = f; bestStart = ord; }
                }
            } else fprintf(stderr, "beam dead\n");
        }
#endif
        ord = bestStart; fullEval();
        (void)saveOrd;
    }
#endif

    double curF = objective(curG, curE, curCost);
    vector<int> bestOrd(ord);
    double bestF = (curCost <= B) ? curF : -1e18;

    // ---------- simulated annealing ----------
    auto sampleTemp = [&]() {
        double s = 0; int c = 0;
        for (int it = 0; it < 2000; it++) {
            int a = 1 + rndInt(N);
            int b = (a < N) ? a + 1 : a - 1; if (b < 1) break;
            int lo = min(a, b);
            int x = ord[lo], y = ord[lo + 1];
            double dG = 0, dE = 0;
            int p = lo > 1 ? ord[lo - 1] : 0, nx = lo + 1 < N ? ord[lo + 2] : 0;
            if (p) { dG += Sg(p, y) - Sg(p, x); dE += Rk(p, y) - Rk(p, x); }
            if (nx) { dG += Sg(x, nx) - Sg(y, nx); dE += Rk(x, nx) - Rk(y, nx); }
            dG += Sg(y, x) - Sg(x, y); dE += Rk(y, x) - Rk(x, y);
            ll dC = PIN[x] * O[y] - PIN[y] * O[x];
            double d = fabs(objective(curG + dG, curE + dE, curCost + dC) - curF);
            if (d > 0) { s += d; c++; }
        }
        return c ? s / c : 1e-4;
    };
    double avgD = sampleTemp();
    fprintf(stderr, "init_over_budget=%d avgD=%.3g initCost/B=%.4f\n", (int)(curCost > B), avgD, (double)curCost / B);
    const double T0 = avgD * T0M, T1 = avgD * T1M;
    const double tEnd = TIME_LIMIT - 0.05;
    double tStart = elapsed();
    double temp = T0;
    long long iter = 0;
    bool quenched = false;


    // ---------- move primitives (return true if accepted) ----------
    auto accept = [&](double nF) { double diff = nF - curF; return diff >= 0 || rnd01() < exp(diff / temp); };
    auto afterAccept = [&]() { if (curCost <= B && curF > bestF) { bestF = curF; bestOrd = ord; } };
    double dG, dE;
    auto E2 = [&](int u, int v, double sgn) { if (u && v) { const SR& w = W[(size_t)u * (N + 1) + v]; dG += sgn * w.s; dE += sgn * w.r; } };
    // move agent at position a to position b
    auto tryInsert = [&](int a, int b) -> bool {
        if (b < 1 || b > N || a == b) return false;
        int x = ord[a];
        if (b < Lw[x] || b > Rw[x]) return false;
        ll dC; dG = 0; dE = 0;
        if (a < b) {
            if (minSuccPos(x) <= b) return false;
            for (int p = a + 1; p <= b; p++) if (p - 1 < Lw[ord[p]]) return false;
            int pa = a > 1 ? ord[a - 1] : 0, na = ord[a + 1], nb = b < N ? ord[b + 1] : 0, ob = ord[b];
            E2(pa, x, -1); E2(x, na, -1); E2(ob, nb, -1);
            E2(pa, na, +1); E2(ob, x, +1); E2(x, nb, +1);
            dC = -O[x] * (PP[b] - PP[a]) + PIN[x] * (T[b + 1] - T[a + 1]);
        } else {
            if (maxPredPos(x) >= b) return false;
            for (int p = b; p <= a - 1; p++) if (p + 1 > Rw[ord[p]]) return false;
            int pb = b > 1 ? ord[b - 1] : 0, ob = ord[b], pa = ord[a - 1], na = a < N ? ord[a + 1] : 0;
            E2(pb, ob, -1); E2(pa, x, -1); E2(x, na, -1);
            E2(pb, x, +1); E2(x, ob, +1); E2(pa, na, +1);
            dC = O[x] * (PP[a - 1] - PP[b - 1]) + PIN[x] * (T[b] - T[a]);
        }
        double nF = objective(curG + dG, curE + dE, curCost + dC);
        if (!accept(nF)) return false;
        if (a < b) { for (int p = a; p < b; p++) ord[p] = ord[p + 1]; ord[b] = x; rebuild(a, b); }
        else { for (int p = a; p > b; p--) ord[p] = ord[p - 1]; ord[b] = x; rebuild(b, a); }
        curG += dG; curE += dE; curCost += dC; curF = nF; afterAccept();
        return true;
    };
    auto trySwap = [&](int a, int b) -> bool {
        if (b < 1 || b > N || a == b) return false;
        int i = min(a, b), j = max(a, b);
        int xi = ord[i], yj = ord[j];
        if (j < Lw[xi] || j > Rw[xi] || i < Lw[yj] || i > Rw[yj]) return false;
        if (minSuccPos(xi) <= j) return false;
        if (maxPredPos(yj) >= i) return false;
        dG = 0; dE = 0;
        int pi = i > 1 ? ord[i - 1] : 0, nj = j < N ? ord[j + 1] : 0;
        if (j == i + 1) {
            E2(pi, xi, -1); E2(xi, yj, -1); E2(yj, nj, -1);
            E2(pi, yj, +1); E2(yj, xi, +1); E2(xi, nj, +1);
        } else {
            int ni = ord[i + 1], pj = ord[j - 1];
            E2(pi, xi, -1); E2(xi, ni, -1); E2(pj, yj, -1); E2(yj, nj, -1);
            E2(pi, yj, +1); E2(yj, ni, +1); E2(pj, xi, +1); E2(xi, nj, +1);
        }
        ll dC = (PIN[yj] - PIN[xi]) * T[i] + PIN[xi] * (T[j] - O[xi] + O[yj]) - PIN[yj] * T[j]
                + (O[yj] - O[xi]) * (PP[j - 1] - PP[i]);
        double nF = objective(curG + dG, curE + dE, curCost + dC);
        if (!accept(nF)) return false;
        ord[i] = yj; ord[j] = xi; rebuild(i, j);
        curG += dG; curE += dE; curCost += dC; curF = nF; afterAccept();
        return true;
    };
    // swap adjacent blocks X=[a..m], Y=[m+1..b] -> Y X
    auto tryBlock = [&](int a, int m, int b) -> bool {
        if (a < 1 || b > N || m < a || m >= b) return false;
        int lx = m - a + 1, ly = b - m;
        for (int p = a; p <= m; p++) {
            int ag = ord[p];
            if (p + ly > Rw[ag]) return false;
            for (int v : succs[ag]) { int pv = pos[v]; if (pv > m && pv <= b) return false; }
        }
        for (int p = m + 1; p <= b; p++) if (p - lx < Lw[ord[p]]) return false;
        dG = 0; dE = 0;
        int pa = a > 1 ? ord[a - 1] : 0, x1 = ord[a], xm = ord[m], y1 = ord[m + 1], yb = ord[b], nb = b < N ? ord[b + 1] : 0;
        E2(pa, x1, -1); E2(xm, y1, -1); E2(yb, nb, -1);
        E2(pa, y1, +1); E2(yb, x1, +1); E2(xm, nb, +1);
        ll sOX = T[m + 1] - T[a], sOY = T[b + 1] - T[m + 1], sPX = PP[m] - PP[a - 1], sPY = PP[b] - PP[m];
        ll dC = sOY * sPX - sOX * sPY;
        double nF = objective(curG + dG, curE + dE, curCost + dC);
        if (!accept(nF)) return false;
        rotate(ord.begin() + a, ord.begin() + m + 1, ord.begin() + b + 1);
        rebuild(a, b);
        curG += dG; curE += dE; curCost += dC; curF = nF; afterAccept();
        return true;
    };

    // candidate lists: best successors / predecessors by linearized edge value
    const int K = min(N - 1, KCAND);
    vector<vector<int>> candS(N + 1), candP(N + 1);
    {
        double scale = Qsum + 50.0 * (N - 1); if (scale < 1) scale = 1;
        vector<pair<double,int>> v; v.reserve(N);
        for (int i = 1; i <= N; i++) {
            v.clear();
            for (int j = 1; j <= N; j++) if (j != i) v.push_back({-(Sg(i, j) / scale - 0.002 * Rk(i, j)), j});
            partial_sort(v.begin(), v.begin() + K, v.end());
            for (int k = 0; k < K; k++) candS[i].push_back(v[k].second);
            v.clear();
            for (int j = 1; j <= N; j++) if (j != i) v.push_back({-(Sg(j, i) / scale - 0.002 * Rk(j, i)), j});
            partial_sort(v.begin(), v.begin() + K, v.end());
            for (int k = 0; k < K; k++) candP[i].push_back(v[k].second);
        }
    }

    if (N >= 2) while (true) {
        if ((iter & 2047) == 0) {
            double t = elapsed();
            if (t > tEnd) break;
            double pr = (t - tStart) / (tEnd - tStart);
            if (pr < QSTART) temp = T0 * pow(T1 / T0, pr / QSTART);
            else {
                if (!quenched) {
                    quenched = true;
                    if (bestF > -1e17) { ord = bestOrd; fullEval(); curF = objective(curG, curE, curCost); }
                }
                temp = T1 * QTEMP;
            }
        }
        iter++;
        int mv = rndInt(100);
        int a = 1 + rndInt(N);
        int x = ord[a];
        if (mv < PTGT) {
            // targeted: bring a good successor y right after x (or x right before y)
            int y = (rndInt(2) ? candS[x][rndInt(K)] : -candP[x][rndInt(K)]);
            if (y > 0) {  // y after x
                int py = pos[y];
                int r = rndInt(TGTR);
                if (r == 0) { if (py > a) tryInsert(py, a + 1); else tryInsert(py, a); }
                else if (r == 1) { if (a < py) tryInsert(a, py - 1); else tryInsert(a, py); }
                else if (r == 2) { if (a + 1 <= N && py != a + 1) trySwap(py, a + 1); }
                else {  // move segment starting at y (length L) to right after x
                    int L = 1 + rndInt(BLT);
                    if (py > a + 1) tryBlock(a + 1, py - 1, min(N, py + L - 1));
                    else if (py + L - 1 < a) tryBlock(py, py + L - 1, a);
                }
            } else {      // y before x
                y = -y; int py = pos[y];
                int r = rndInt(TGTR - 1);
                if (r == 0) { if (py > a) tryInsert(py, a); else tryInsert(py, a - 1); }
                else if (r == 1) { if (a < py) tryInsert(a, py); else tryInsert(a, py + 1); }
                else {  // move segment starting at x (length L) to right before y
                    int L = 1 + rndInt(BLT);
                    int e = min(N, a + L - 1);
                    if (py > e) tryBlock(a, e, py - 1);
                    else if (py < a) tryBlock(py, a - 1, e);
                }
            }
        } else if (mv < PTGT + PBLK) {
            int lx = 1 + rndInt(BLX);
            int ly = (rndInt(FARP) == 0) ? 1 + rndInt(N) : 1 + rndInt(BLY);
            tryBlock(a, a + lx - 1, a + lx - 1 + ly);
        } else if (mv < PTGT + PBLK + PINS) {
            int b;
            if (rndInt(2)) { int w = 1 + rndInt(WIN); b = a + (rndInt(2) ? w : -w); }
            else b = Lw[x] + rndInt(Rw[x] - Lw[x] + 1);
            tryInsert(a, b);
        } else {
            int b;
            if (rndInt(2)) { int w = 1 + rndInt(WIN); b = a + (rndInt(2) ? w : -w); }
            else b = Lw[x] + rndInt(Rw[x] - Lw[x] + 1);
            trySwap(a, b);
        }
    }
    if (bestF < -1e17) bestOrd = ord;  // never found budget-feasible state: output current
    // final safety: verify validity of bestOrd; if invalid, try current ord
    string outS; outS.reserve(N * 4);
    for (int k = 1; k <= N; k++) { outS += to_string(bestOrd[k]); outS += (k == N ? '\n' : ' '); }
    fputs(outS.c_str(), stdout);
    fprintf(stderr, "iter=%lld bestF=%.9f\n", iter, bestF);
    return 0;
}
