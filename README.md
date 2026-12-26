# Erdős Problem #979 ($k = 4$) — Explicit 5-Way Sum of Four Fourth Powers of Primes ($M_4(5) \le 4{,}185{,}906{,}307{,}332{,}036{,}004$)

**Status:** Partial finite computational advance (first explicit 5-way witness for $k = 4$, proving $M_4(5) < \infty$). This does **not** solve Erdős Problem #979 ($\limsup f_k(n) = \infty$ remains open for all $k \ge 4$).

## Problem Statement

For $k \ge 2$, let
$$U_k(n) = \#\{(p_1, \dots, p_k) \text{ primes},\; p_1 \le \dots \le p_k : p_1^k + \dots + p_k^k = n\},$$
and let $M_k(r) = \min\{n \ge 1 : U_k(n) \ge r\}$. Erdős Problem #979 asks whether $\limsup_{n \to \infty} U_k(n) = \infty$ for every $k \ge 2$. The cases $k = 2$ (Erdős 1937) and $k = 3$ (Kitamura 2026; Wang–Zhang 2026) are proved; $k \ge 4$ remains open (Wang–Zhang proved $U_4(n) \ge 2$ infinitely often).

## Prior Work & New Frontier

- **Erdős Problem a Day working report (28 July 2026) & OEIS A349764 (M. S. Branicky, 2021):** Established exact values $M_4(1..4) = 64,\; 726{,}724,\; 141{,}339{,}844,\; 199{,}898{,}912{,}404$, with $U_4(n) \le 4$ below $5.21 \times 10^{12}$, noting that $M_4(5)$ might even be infinite as far as was known.
- **jartox11 (`erdos-mining/problems/979`, Dec 2026):** Reported an exhaustive search showing $U_4(n) \le 4$ for all $n < 10^{17}$ (finding $1{,}037$ integers with $U_4(n) = 4$), giving the lower bound $M_4(5) \ge 10^{17}$ (independently reproduced on Erdős Problem a Day up to $10^{15}$), and reported no 5-way integer found in a non-exhaustive pass up to $1.1 \times 10^{18}$.
- **This repository:** Establishes the **first explicit integer with five representations as a sum of four fourth powers of primes**, proving the upper bound $M_4(5) \le 4{,}185{,}906{,}307{,}332{,}036{,}004 \approx 4.1859 \times 10^{18}$. Using `jartox11`'s $10^{17}$ lower-bound result (independently verified on Erdős Problem a Day up to $10^{15}$) for the lower endpoint gives the bracket
  $$10^{17} \le M_4(5) \le 4{,}185{,}906{,}307{,}332{,}036{,}004 \approx 4.1859 \times 10^{18}.$$
  All **20 primes** across the five quadruples are **strictly distinct**, so this simultaneously gives an explicit upper bound for the strictly-distinct-primes variant as well.

## Certified 5-Way Witness

$$N = 4{,}185{,}906{,}307{,}332{,}036{,}004$$

| # | Prime quadruple $(p < q < r < s)$ | $p^4 + q^4 + r^4 + s^4$ |
|---:|---|---:|
| 1 | $(4799,\; 26227,\; 27793,\; 42013)$ | $4{,}185{,}906{,}307{,}332{,}036{,}004$ |
| 2 | $(5783,\; 22229,\; 27107,\; 42943)$ | $4{,}185{,}906{,}307{,}332{,}036{,}004$ |
| 3 | $(7841,\; 16481,\; 17029,\; 44789)$ | $4{,}185{,}906{,}307{,}332{,}036{,}004$ |
| 4 | $(20347,\; 21059,\; 36767,\; 37561)$ | $4{,}185{,}906{,}307{,}332{,}036{,}004$ |
| 5 | $(26921,\; 27031,\; 32303,\; 37783)$ | $4{,}185{,}906{,}307{,}332{,}036{,}004$ |

- **Exact multiplicity:** Exhaustive meet-in-the-middle over **all** $4{,}692$ primes $2 \le p \le \lfloor N^{1/4} \rfloor = 45{,}232$ (including $p = 2, 3, 5$) proves **$U_4(N) = 5$ exactly** (no 6th representation exists).
- **Singular-series optimality:** $N \equiv 4 \pmod{240}$ and $N \equiv 10{,}455 \pmod{63{,}427}$, i.e., $N \equiv 0 \pmod{17}$, $0 \pmod{41}$, $3 \pmod{13}$, $4 \pmod{7}$ — one of the 9 maximal local-density residue classes modulo $17 \cdot 13 \cdot 41 \cdot 7 = 63{,}427$ (local singular-series boost $2.3906 \times 1.9259 \times 1.5990 \times 1.1235 = 8.270\times$ above average, giving an $8.27^5 \approx 38{,}700\times$ boost to 5-way collisions per residue class).

## Dual Independent Implementations & Verification

1. `src/find_m4_5.cpp` — 4-threaded modular meet-in-the-middle search over $7 \le p \le 46{,}300$ targeting the maximal singular-series residue classes modulo $63{,}427$ with a 2-bit counting Bloom filter (`2^34` counters) and exact parallel reconstruction.
2. `src/exact_count_target.cpp` — Completely independent, unfiltered meet-in-the-middle exact solver over **all** primes $2 \le p \le \lfloor N^{1/4} \rfloor$, reproducing all four baselines $M_4(1..4)$ and proving $U_4(4{,}185{,}906{,}307{,}332{,}036{,}004) = 5$ exactly in `< 0.5 s`.
3. `verify.py` — Pure Python (stdlib only, `< 0.5 s`) deterministic verifier that exhaustively recounts $M_4(1..4)$ in pure Python, verifies exact primality, distinctness, ordering, and $p^4+q^4+r^4+s^4 = N$ for all 5 quadruples (20 distinct primes), and includes 3 planted-fault negative controls.

```sh
python3 verify.py              # Instant deterministic check (< 0.5 s)
python3 verify.py --self-test  # Control + 3 planted-fault negative controls
```

## Scope Caveat

This witness is an **upper bound** on $M_4(5)$, not a proof that $4{,}185{,}906{,}307{,}332{,}036{,}004$ is the minimal 5-way integer (there could exist a smaller 5-way integer below $4.1859 \times 10^{18}$ in another residue class; the $10^{17}$ lower endpoint in the bracket above relies on `jartox11`'s result, independently reproduced by Erdős Problem a Day up to $10^{15}$). The unboundedness conjecture $\limsup U_4(n) = \infty$ remains open.
