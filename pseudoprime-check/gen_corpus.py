#!/usr/bin/env python3
"""素数判定の検査用コーパスを作る。

出力(標準出力)はタブ区切りで「分類 正解(1=素数, 0=合成数) n 根拠」。
合成数の根拠は実際に割り切れる因数で、ここで n % f == 0 を確かめてから書く。
素数の根拠は Lucas–Lehmer(メルセンヌ素数)、Pépin(フェルマー素数)、
決定的な Miller-Rabin(最初の13個の素数を底にすると ψ13 未満で決定的)のどれか。

使い方: gen_corpus.py small-2p32.tsv > corpus.tsv
"""
import random
import sys

import gmpy2
import sympy

FIRST_PRIMES = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41]

out = []


def emit(cat, truth, n, why):
    n = int(n)
    if truth == 0:
        f = int(why)
        assert 1 < f < n and n % f == 0, (cat, n, f)
    out.append(f"{cat}\t{truth}\t{n}\t{why}")


def strong_prp(n, a):
    """n が底 a の強確率的素数か(ライブラリを使わない素の実装)"""
    if n % 2 == 0:
        return n == 2
    a %= n
    if a == 0:
        return True
    d, s = n - 1, 0
    while d % 2 == 0:
        d //= 2
        s += 1
    x = pow(a, d, n)
    if x in (1, n - 1):
        return True
    for _ in range(s - 1):
        x = x * x % n
        if x == n - 1:
            return True
    return False


PSI13 = 3317044064679887385961981


def proven_prime_small(n):
    """n < ψ13 なら、最初の13個の素数を底にした MR は決定的"""
    assert n < PSI13
    if n < 2:
        return False
    for p in FIRST_PRIMES:
        if n % p == 0:
            return n == p
    return all(strong_prp(n, a) for a in FIRST_PRIMES)


def small_factor(n, limit=1 << 20):
    for p in range(2, limit):
        if n % p == 0:
            return p
    return None


def factor_small(n):
    fs, p = [], 2
    while p * p <= n:
        while n % p == 0:
            fs.append(p)
            n //= p
        p += 1 if p == 2 else 2
    if n > 1:
        fs.append(n)
    return fs


# 1. 2^32 未満の総当たりの結果(gen_small)。底2の擬素数はカーマイケル数かどうかも見る
for line in open(sys.argv[1]):
    cat, n, f = line.split()
    n, f = int(n), int(f)
    emit(cat, 0, n, f)
    if cat in ("spsp2", "psp2"):
        fs = factor_small(n)
        if len(fs) >= 2 and len(set(fs)) == len(fs) and all((n - 1) % (p - 1) == 0 for p in fs):
            emit("carmichael", 0, n, f)

# 2. 最初の k 個の素数を底にした強擬素数の最小値 ψ_k(OEIS A014233)。
#    固定の底で決定的にしている実装を、その範囲のすぐ外で試す
PSI = {1: 2047, 2: 1373653, 3: 25326001, 4: 3215031751, 5: 2152302898747,
       6: 3474749660383, 7: 341550071728321, 8: 341550071728321,
       9: 3825123056546413051, 10: 3825123056546413051, 11: 3825123056546413051,
       12: 318665857834031151167461, 13: PSI13}
seen = set()
for k, n in PSI.items():
    assert all(strong_prp(n, a) for a in FIRST_PRIMES[:k]), k
    if k < 13 and PSI[k + 1] != n:
        assert not strong_prp(n, FIRST_PRIMES[k]), k  # 次の底では落ちる
    if n in seen:
        continue
    seen.add(n)
    f = min(sympy.factorint(n))
    emit("psi", 0, n, f)

# 3. src/fiblucas_tf.c の is_prime64 の底(Sinclair の7個)が n の倍数になる合成数。
#    is_prime64 はその底を飛ばす。40未満の因数を持たない約数だけが対象になる
for b in [2, 325, 9375, 28178, 450775, 9780504, 1795265022]:
    for d in sympy.divisors(b):
        if d > 40 and all(d % r for r in range(2, 40)) and not proven_prime_small(d):
            emit("sinclair0", 0, d, min(sympy.factorint(d)))

# 4. 平方数(Lucas の D の探索は平方数で終わらないので、先に除く必要がある)
for p in [41, 43, 1093, 3511, 65521, 4294967291, 2**31 - 1, 2**61 - 1, 2**89 - 1,
          2**127 - 1, 2**521 - 1, 2**1279 - 1, 2**2203 - 1]:
    emit("square", 0, p * p, p)
emit("square", 0, 3 * 3 * 1093 * 1093, 3)

# 5. 合成数のフェルマー数 F_k = 2^(2^k)+1。底2の強擬素数で、F_12 以降は3000ビットを超える
FERMAT_FACTOR = {5: 641, 6: 274177, 7: 59649589127497217, 8: 1238926361552897,
                 9: 2424833, 10: 45592577, 11: 319489, 12: 114689, 13: 2710954639361}
for k, f in FERMAT_FACTOR.items():
    n = 2**(2**k) + 1
    assert strong_prp(n, 2)
    emit("fermat", 0, n, f)

# 6. 合成数のメルセンヌ数 2^p-1(p は素数)。これも底2の強擬素数
def mersenne_factor(p, kmax=2000000):
    """2^p-1 の 2kp+1 型の因数を k <= kmax で探す"""
    for k in range(1, kmax):
        q = 2 * k * p + 1
        if pow(2, p, q) == 1:
            return q
    return None


mers = []
p = 3
while len(mers) < 25:  # 小さい方から、因数がすぐ見つかるもの
    p = int(gmpy2.next_prime(p))
    f = mersenne_factor(p)
    if f is not None and f != 2**p - 1:
        mers.append((p, f))
for lo in (1000, 3000, 4500, 8000):  # 大きいもの。3000ビットを超えると CM は底2の MR だけになる
    p, got = lo, 0
    while got < 2:
        p = int(gmpy2.next_prime(p))
        f = mersenne_factor(p, 200000)
        if f is not None:
            mers.append((p, f))
            got += 1
for p, f in mers:
    n = 2**p - 1
    assert strong_prp(n, 2)
    emit("mersenne", 0, n, f)

# 7. n = p(2p-1) 型の底2強擬素数を、ビット数を指定して作る。
#    p ≡ 1 (mod 4) なら 2p-1 ≡ 1 (mod 8) で 2 は 2p-1 の平方剰余になり、
#    2^(p-1) ≡ 1 (mod 2p-1) が成り立つ。残りの条件(v2 の一致)は作ってから確かめる。
#    最上位ビットが立った 64 の倍数のビット数にすると、mr2fs の対象になる
rng = random.Random(20261214)
SMALL_PRIMORIAL = int(gmpy2.primorial(20000))


def construct(bits, count):
    lo = gmpy2.isqrt(2**(bits - 1) // 2) + 1
    hi = gmpy2.isqrt(2**bits // 2)
    got = 0
    while got < count:
        p = rng.randrange(int(lo), int(hi))
        p += (1 - p) % 4
        if gmpy2.gcd(p * (2 * p - 1), SMALL_PRIMORIAL) != 1:
            continue
        if not gmpy2.is_prime(p) or not gmpy2.is_prime(2 * p - 1):
            continue
        n = p * (2 * p - 1)
        if n.bit_length() != bits or not strong_prp(n, 2):
            continue
        emit(f"pq{bits}", 0, n, p)
        got += 1


for bits, count in [(62, 5), (63, 5), (64, 10), (128, 5), (1024, 3), (2048, 2), (3072, 1), (4096, 1)]:
    construct(bits, count)
    print(f"pq{bits} done", file=sys.stderr)

# 8. 素数。素数を合成数と誤るほうの検査
for p in [2, 3, 5, 7, 13, 17, 19, 31, 61, 89, 107, 127, 521, 607, 1279, 2203, 2281, 3217, 4253, 4423]:
    n = 2**p - 1
    if p > 2:
        s = 4
        for _ in range(p - 2):
            s = (s * s - 2) % n
        assert s == 0, p
    emit("prime-mersenne", 1, n, "Lucas-Lehmer")
for k in range(5):
    n = 2**(2**k) + 1
    assert k == 0 or pow(3, (n - 1) // 2, n) == n - 1
    emit("prime-fermat", 1, n, "Pepin")
for n in [2**31 - 1, 2**32 - 5, 2**32 + 15, 2**62 - 57, 2**63 - 25, 2**63 + 29, 2**64 - 59, 2**64 + 13,
          2**80 - 65]:
    assert proven_prime_small(n), n
    emit("prime-edge", 1, n, "MR13")

print("\n".join(dict.fromkeys(out)))
