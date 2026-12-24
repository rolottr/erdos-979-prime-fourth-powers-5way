#include <bits/stdc++.h>
#include <thread>
using namespace std;

static inline uint64_t splitmix64(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

struct Pair {
    uint64_t sum;
    uint32_t i;
    uint32_t j;
};

int main(int argc, char** argv) {
    uint64_t P_MAX = (argc >= 2) ? stoull(argv[1]) : 46300;
    int N_CLASSES = (argc >= 3) ? stoi(argv[2]) : 27;
    int N_THREADS = 4;

    vector<bool> is_comp(P_MAX + 1, false);
    vector<uint64_t> primes, p4;
    for (uint64_t i = 2; i <= P_MAX; ++i) {
        if (!is_comp[i]) {
            if (i >= 7) {
                primes.push_back(i);
                uint64_t sq = i * i;
                p4.push_back(sq * sq);
            }
            for (uint64_t j = i * i; j <= P_MAX; j += i) is_comp[j] = true;
        }
    }
    uint32_t NP = (uint32_t)primes.size();
    cerr << "P_MAX=" << P_MAX << " NP=" << NP << " pairs=" << (uint64_t)NP*(NP+1)/2 << "\n";

    const uint32_t M = 17u * 13u * 41u * 7u;
    auto crt = [](uint32_t t17, uint32_t t13, uint32_t t41, uint32_t t7) -> uint32_t {
        for (uint32_t x = 0; x < 17u * 13u * 41u * 7u; ++x)
            if (x % 17 == t17 && x % 13 == t13 && x % 41 == t41 && x % 7 == t7) return x;
        return 0;
    };
    vector<pair<int,uint32_t>> r41_rank;
    {
        set<uint32_t> R41;
        for (uint32_t a = 1; a < 41; ++a) R41.insert((a*a*a*a) % 41);
        vector<int> p2(41, 0), p4c(41, 0);
        for (uint32_t a : R41) for (uint32_t b : R41) p2[(a+b)%41]++;
        for (int a = 0; a < 41; ++a) for (int b = 0; b < 41; ++b) p4c[(a+b)%41] += p2[a]*p2[b];
        for (uint32_t t = 0; t < 41; ++t) r41_rank.push_back({p4c[t], t});
        sort(r41_rank.rbegin(), r41_rank.rend());
    }
    uint32_t t13s[3] = {1, 3, 9};
    uint32_t t7s[3] = {1, 2, 4};
    vector<uint32_t> targets;
    for (auto &pr41 : r41_rank) {
        for (uint32_t t13 : t13s) {
            for (uint32_t t7 : t7s) {
                targets.push_back(crt(0, t13, pr41.second, t7));
                if ((int)targets.size() >= N_CLASSES) break;
            }
            if ((int)targets.size() >= N_CLASSES) break;
        }
        if ((int)targets.size() >= N_CLASSES) break;
    }

    uint64_t N2 = (uint64_t)NP * (NP + 1) / 2;
    vector<uint32_t> cnt(M, 0);
    for (uint32_t j = 0; j < NP; ++j) {
        uint32_t rj = (uint32_t)(p4[j] % M);
        for (uint32_t i = 0; i <= j; ++i) {
            uint32_t r = rj + (uint32_t)(p4[i] % M);
            if (r >= M) r -= M;
            cnt[r]++;
        }
    }
    vector<uint32_t> off(M + 1, 0);
    for (uint32_t m = 0; m < M; ++m) off[m + 1] = off[m] + cnt[m];
    vector<Pair> pairs(N2);
    vector<uint32_t> cur = off;
    for (uint32_t j = 0; j < NP; ++j) {
        uint64_t pj4 = p4[j];
        uint32_t rj = (uint32_t)(pj4 % M);
        for (uint32_t i = 0; i <= j; ++i) {
            uint32_t r = rj + (uint32_t)(p4[i] % M);
            if (r >= M) r -= M;
            pairs[cur[r]++] = {p4[i] + pj4, i, j};
        }
    }
    cerr << "Pair buckets built (" << N2 << " pairs).\n";

    // 4 GB 2-bit counter array: 2^34 counters
    const uint64_t N_WORDS = 1ULL << 29;
    const uint64_t MASK = (1ULL << 34) - 1;
    vector<uint64_t> bloom(N_WORDS, 0);

    int total_found_5 = 0;
    for (int ci = 0; ci < (int)targets.size(); ++ci) {
        uint32_t T = targets[ci];
        fill(bloom.begin(), bloom.end(), 0ULL);
        vector<vector<uint64_t>> cand_tls(N_THREADS);
        vector<uint64_t> quad_cnt(N_THREADS, 0);

        auto worker = [&](int tid) {
            auto &cands = cand_tls[tid];
            cands.reserve(200000);
            uint64_t qcnt = 0;
            uint64_t* bptr = bloom.data();
            for (uint32_t r = tid; r < NP; r += N_THREADS) {
                uint64_t pr4 = p4[r];
                uint32_t rr = (uint32_t)(pr4 % M);
                for (uint32_t s = r; s < NP; ++s) {
                    uint64_t sum_rs = pr4 + p4[s];
                    uint32_t br = rr + (uint32_t)(p4[s] % M);
                    if (br >= M) br -= M;
                    uint32_t need = (T >= br) ? (T - br) : (T + M - br);
                    uint32_t lo = off[need], hi = off[need + 1];
                    for (uint32_t idx = lo; idx < hi; ++idx) {
                        if (pairs[idx].j > r) break;
                        uint64_t S = pairs[idx].sum + sum_rs;
                        qcnt++;
                        uint64_t h = splitmix64(S) & MASK;
                        uint64_t widx = h >> 5;
                        unsigned shift = (unsigned)((h & 31) * 2);
                        uint64_t cur_w = __atomic_load_n(&bptr[widx], __ATOMIC_RELAXED);
                        while (true) {
                            uint64_t v = (cur_w >> shift) & 3ULL;
                            if (v == 3ULL) {
                                cands.push_back(S);
                                break;
                            }
                            uint64_t nxt_w = (cur_w & ~(3ULL << shift)) | ((v + 1ULL) << shift);
                            if (__atomic_compare_exchange_n(&bptr[widx], &cur_w, nxt_w, true, __ATOMIC_RELAXED, __ATOMIC_RELAXED))
                                break;
                        }
                    }
                }
            }
            quad_cnt[tid] = qcnt;
        };

        vector<thread> ths;
        for (int t = 0; t < N_THREADS; ++t) ths.emplace_back(worker, t);
        for (auto &t : ths) t.join();

        uint64_t total_q = 0;
        vector<uint64_t> all_cands;
        for (int t = 0; t < N_THREADS; ++t) {
            total_q += quad_cnt[t];
            all_cands.insert(all_cands.end(), cand_tls[t].begin(), cand_tls[t].end());
        }
        sort(all_cands.begin(), all_cands.end());
        vector<uint64_t> hot;
        for (size_t k = 1; k < all_cands.size(); ++k) {
            if (all_cands[k] == all_cands[k - 1] && (hot.empty() || hot.back() != all_cands[k]))
                hot.push_back(all_cands[k]);
        }
        cerr << "Class " << ci << " (T=" << T << "): quads=" << total_q << " cands=" << all_cands.size() << " hot=" << hot.size() << "\n";

        if (!hot.empty()) {
            const uint64_t HMASK = (1ULL << 20) - 1;
            vector<uint64_t> hbits(1ULL << 14, 0);
            unordered_set<uint64_t> hot_set(hot.begin(), hot.end());
            for (uint64_t S : hot) {
                uint64_t h = splitmix64(S ^ 0x123456789abcdef0ULL) & HMASK;
                hbits[h >> 6] |= (1ULL << (h & 63));
            }
            vector<vector<pair<uint64_t, array<uint64_t,4>>>> found_tls(N_THREADS);
            auto rworker = [&](int tid) {
                auto &out = found_tls[tid];
                for (uint32_t r = tid; r < NP; r += N_THREADS) {
                    uint64_t pr4 = p4[r];
                    uint32_t rr = (uint32_t)(pr4 % M);
                    for (uint32_t s = r; s < NP; ++s) {
                        uint64_t sum_rs = pr4 + p4[s];
                        uint32_t br = rr + (uint32_t)(p4[s] % M);
                        if (br >= M) br -= M;
                        uint32_t need = (T >= br) ? (T - br) : (T + M - br);
                        uint32_t lo = off[need], hi = off[need + 1];
                        for (uint32_t idx = lo; idx < hi; ++idx) {
                            if (pairs[idx].j > r) break;
                            uint64_t S = pairs[idx].sum + sum_rs;
                            uint64_t h = splitmix64(S ^ 0x123456789abcdef0ULL) & HMASK;
                            if ((hbits[h >> 6] >> (h & 63)) & 1ULL) {
                                if (hot_set.count(S)) {
                                    out.push_back({S, {primes[pairs[idx].i], primes[pairs[idx].j], primes[r], primes[s]}});
                                }
                            }
                        }
                    }
                }
            };
            vector<thread> rths;
            for (int t = 0; t < N_THREADS; ++t) rths.emplace_back(rworker, t);
            for (auto &t : rths) t.join();

            unordered_map<uint64_t, vector<array<uint64_t,4>>> reps;
            for (int t = 0; t < N_THREADS; ++t)
                for (auto &kv : found_tls[t]) reps[kv.first].push_back(kv.second);
            int c4 = 0, c5 = 0;
            for (auto &kv : reps) {
                if (kv.second.size() == 4) c4++;
                if (kv.second.size() >= 5) {
                    c5++;
                    total_found_5++;
                    cout << "FOUND_MULT=" << kv.second.size() << " N=" << kv.first << " T=" << T << "\n";
                    for (auto &q : kv.second) {
                        cout << "  " << q[0] << "^4 + " << q[1] << "^4 + " << q[2] << "^4 + " << q[3] << "^4 = " << kv.first << "\n";
                    }
                    cout.flush();
                }
            }
            cerr << "  -> verified hot: 4-way=" << c4 << " >=5-way=" << c5 << "\n";
        }
    }
    cerr << "DONE. total_found_5=" << total_found_5 << "\n";
    return 0;
}
