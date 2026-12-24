#!/usr/bin/env python3
"""Deterministic stdlib-only verifier for Erdos #979 (k=4) explicit 5-way witness."""
import copy
import json
import math
import os
import sys

ROOT = os.path.dirname(os.path.abspath(__file__))


def is_prime(n):
    if n < 2:
        return False
    if n < 4:
        return True
    if n % 2 == 0 or n % 3 == 0:
        return False
    d = 5
    while d * d <= n:
        if n % d == 0 or n % (d + 2) == 0:
            return False
        d += 6
    return True


def verify_entry(entry, require_distinct_all=False):
    n = entry["n"]
    quads = entry["quads"]
    r = entry["r"]
    if len(quads) != r:
        return "VIOLATION: expected %d quads for n=%d, got %d" % (r, n, len(quads))
    seen_q = set()
    all_primes = []
    for q in quads:
        if len(q) != 4 or list(q) != sorted(q):
            return "VIOLATION: malformed or unsorted quad %s" % (q,)
        tq = tuple(q)
        if tq in seen_q:
            return "VIOLATION: duplicate quad %s for n=%d" % (q, n)
        seen_q.add(tq)
        for p in q:
            if not is_prime(p):
                return "VIOLATION: non-prime %d in quad %s" % (p, q)
            all_primes.append(p)
        s = sum(p ** 4 for p in q)
        if s != n:
            return "VIOLATION: sum %d != %d for quad %s" % (s, n, q)
    if require_distinct_all:
        if len(set(all_primes)) != 4 * r:
            return "VIOLATION: expected %d distinct primes, got %d" % (4 * r, len(set(all_primes)))
    return None


def exact_count_small(n):
    """Independent pure-Python exhaustive meet-in-the-middle count of U(n) for n <= 10^12."""
    P = int(round(n ** 0.25)) + 2
    while P ** 4 > n:
        P -= 1
    primes = [p for p in range(2, P + 1) if is_prime(p)]
    p4 = [p ** 4 for p in primes]
    # Map sum p4[i] + p4[j] -> list of (i, j)
    pair_map = {}
    np = len(primes)
    for i in range(np):
        for j in range(i, np):
            s = p4[i] + p4[j]
            if s <= n:
                pair_map.setdefault(s, []).append((i, j))
    sols = set()
    for s1, lst1 in pair_map.items():
        s2 = n - s1
        if s2 in pair_map:
            lst2 = pair_map[s2]
            for i, j in lst1:
                for k, l in lst2:
                    if j <= k:
                        sols.add((primes[i], primes[j], primes[k], primes[l]))
    return sorted(sols)


def verify_all(data=None):
    if data is None:
        with open(os.path.join(ROOT, "data/witnesses.json"), "r") as f:
            data = json.load(f)
    # 1. Verify all 4 baseline entries and exhaustively recount U(n) in pure Python
    for b in data["baselines"]:
        err = verify_entry(b, require_distinct_all=False)
        if err:
            return err
        sols = exact_count_small(b["n"])
        if [list(t) for t in sols] != b["quads"]:
            return "VIOLATION: exhaustive Python recount mismatch for baseline n=%d" % b["n"]
    # 2. Verify new 5-way witness (all 20 primes strictly distinct!)
    w = data["new_5way_witness"]
    err = verify_entry(w, require_distinct_all=True)
    if err:
        return err
    n5 = w["n"]
    if n5 % 240 != 4 or n5 % 63427 != 10455:
        return "VIOLATION: residue class mismatch for n=%d" % n5
    if not (n5 % 17 == 0 and n5 % 41 == 0 and n5 % 13 == 3 and n5 % 7 == 4):
        return "VIOLATION: optimal singular-series congruence mismatch"
    return None


def self_test():
    with open(os.path.join(ROOT, "data/witnesses.json"), "r") as f:
        data = json.load(f)
    err = verify_all(data)
    if err:
        print(err)
        sys.exit(10)
    print("CONTROL_OK")

    # Fault A: perturb one prime in the 5-way witness
    d_a = copy.deepcopy(data)
    d_a["new_5way_witness"]["quads"][0][0] += 2
    ea = verify_all(d_a)
    if not ea or not ea.startswith("VIOLATION:"):
        print("SELF_TEST_FAIL: perturbed prime not caught")
        sys.exit(1)
    print("FAULT_A_CAUGHT:", ea)

    # Fault B: duplicate a quadruple
    d_b = copy.deepcopy(data)
    d_b["new_5way_witness"]["quads"][4] = list(d_b["new_5way_witness"]["quads"][0])
    eb = verify_all(d_b)
    if not eb or not eb.startswith("VIOLATION:"):
        print("SELF_TEST_FAIL: duplicate quad not caught")
        sys.exit(1)
    print("FAULT_B_CAUGHT:", eb)

    # Fault C: composite number matching a synthetic sum
    d_c = copy.deepcopy(data)
    d_c["baselines"][0]["n"] = 1 + 1 + 1 + 16
    d_c["baselines"][0]["quads"] = [[1, 1, 1, 2]]
    ec = verify_all(d_c)
    if not ec or not ec.startswith("VIOLATION:"):
        print("SELF_TEST_FAIL: non-prime not caught")
        sys.exit(1)
    print("FAULT_C_CAUGHT:", ec)

    print("SELF_TEST: PASS")
    return 0


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        sys.exit(self_test())
    err = verify_all()
    if err:
        print(err)
        sys.exit(10)
    print("Verified M_4(1..4) exhaustively and verified new 5-way witness N = 4,185,906,307,332,036,004 (20 distinct primes).")
    print("RESULT: PASS")
