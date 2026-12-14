#!/usr/bin/env python3
"""1次式の族 p_i = a_i m + b_i(と定数 C の積)で、
p_i - 1 | n - 1 かつ p_i + 1 | n + 1 が Q[m] の恒等式として成り立つものを、グレブナー基底で求める。

n = C * prod_j p_j(m)。p_i は1次式なので、p_i = s(s = ±1)となる m はただ1つで、
そこで n = s になればよい。m のアフィン変換で p_1 = m としてよい。
a_j != 0(と C != 0)は、補助変数 t で t * prod(a) * C = 1 として課す。

使い方: linear_families.py <k(素因数の個数)> <C|noC>
"""
import sys

from sympy import factor, groebner, prod, symbols, together

k = int(sys.argv[1])
with_C = sys.argv[2] == "C"
m, t = symbols("m t")
a = symbols(f"a2:{k + 1}")
b = symbols(f"b2:{k + 1}")
C = symbols("C") if with_C else 1
f = [m] + [a[i] * m + b[i] for i in range(k - 1)]
F = C * prod(f)
eqs = []
for fi in f:
    ai, bi = fi.coeff(m, 1), fi.subs(m, 0)
    for s in (1, -1):
        num, _ = together(F.subs(m, (s - bi) / ai) - s).as_numer_denom()
        eqs.append(num)
eqs.append(t * prod(a) * C - 1)
gens = list(a) + list(b) + ([C] if with_C else [])
G = groebner(eqs, *gens, t, order="lex")
print(f"k={k} 定数C={'あり' if with_C else 'なし'}: 基底 {len(G.exprs)} 本")
for g in G.exprs:
    print("  ", factor(g))
