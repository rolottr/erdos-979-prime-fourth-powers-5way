#include <bits/stdc++.h>
using namespace std;

// Independent exact solver: given target N, exhaustively finds ALL unordered quadruples
// of primes 2 <= p <= q <= r <= s with p^4 + q^4 + r^4 + s^4 = N using meet-in-the-middle
// over ALL primes <= floor(N^(1/4)) (no modular filtering, includes p = 2, 3, 5).

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    uint64_t N = stoull(argv[1]);
    uint64_t P = (uint64_t)pow((long double)N, 0.25L) + 2;
    while (P > 0 && (unsigned __int128)P*P*P*P > N) --P;
    vector<bool> comp(P + 1, false);
    vector<uint64_t> primes, p4;
    for (uint64_t i = 2; i <= P; ++i) {
        if (!comp[i]) {
            primes.push_back(i);
            uint64_t sq = i * i;
            p4.push_back(sq * sq);
            for (uint64_t j = i * i; j <= P; j += i) comp[j] = true;
        }
    }
    size_t NP = primes.size();
    struct P2 { uint64_t s; uint32_t i, j; };
    vector<P2> pairs;
    pairs.reserve(NP * (NP + 1) / 2);
    for (uint32_t i = 0; i < NP; ++i)
        for (uint32_t j = i; j < NP; ++j)
            if (p4[i] + p4[j] <= N)
                pairs.push_back({p4[i] + p4[j], i, j});
    sort(pairs.begin(), pairs.end(), [](const P2& a, const P2& b){
        return a.s < b.s;
    });

    vector<array<uint64_t,4>> sols;
    size_t L = 0, R = pairs.size();
    if (R > 0) --R;
    while (L <= R && pairs.size() > 0) {
        uint64_t s = pairs[L].s + pairs[R].s;
        if (s < N) {
            ++L;
        } else if (s > N) {
            if (R == 0) break;
            --R;
        } else {
            uint64_t sl = pairs[L].s, sr = pairs[R].s;
            size_t L2 = L;
            while (L2 < pairs.size() && pairs[L2].s == sl) ++L2;
            size_t R2 = R;
            while (R2 > 0 && pairs[R2 - 1].s == sr) --R2;
            for (size_t a = L; a < L2; ++a) {
                for (size_t b = R2; b <= R; ++b) {
                    if (pairs[a].j <= pairs[b].i) {
                        sols.push_back({primes[pairs[a].i], primes[pairs[a].j], primes[pairs[b].i], primes[pairs[b].j]});
                    }
                }
            }
            L = L2;
            if (R2 == 0) break;
            R = R2 - 1;
        }
    }
    sort(sols.begin(), sols.end());
    sols.erase(unique(sols.begin(), sols.end()), sols.end());
    cout << "N=" << N << " P_MAX=" << P << " NP=" << NP << " U=" << sols.size() << "\n";
    for (auto &q : sols) {
        cout << q[0] << "," << q[1] << "," << q[2] << "," << q[3] << "\n";
    }
    return 0;
}
