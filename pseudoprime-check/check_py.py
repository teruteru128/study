#!/usr/bin/env python3
"""Python から呼べる素数判定の実装を検査する(出力の形式は check_c と同じ)。

  gmpy2_prime   gmpy2.is_prime(n)(GMP の mpz_probab_prime_p、reps=25)
  gmpy2_bpsw    gmpy2.is_bpsw_prp(n)
  gmpy2_sbpsw   gmpy2.is_strong_bpsw_prp(n)
  sympy         sympy.isprime(n)
  openssl       OpenSSL の BN_check_prime(ctypes 経由)

使い方:
  check_py.py corpus corpus.tsv > res-py.tsv
  check_py.py windows windows.txt     (check_c windows が書いた正解と突き合わせる)
"""
import ctypes
import ctypes.util
import sys

import gmpy2
import sympy

sys.set_int_max_str_digits(0)

_crypto = ctypes.CDLL(ctypes.util.find_library("crypto") or "libcrypto.so.3")
_crypto.BN_new.restype = ctypes.c_void_p
_crypto.BN_CTX_new.restype = ctypes.c_void_p
_crypto.BN_dec2bn.argtypes = [ctypes.POINTER(ctypes.c_void_p), ctypes.c_char_p]
_crypto.BN_check_prime.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p]
_crypto.BN_free.argtypes = [ctypes.c_void_p]
_ctx = _crypto.BN_CTX_new()


def openssl_prime(n):
    if n < 0:
        return None
    bn = ctypes.c_void_p(None)
    assert _crypto.BN_dec2bn(ctypes.byref(bn), str(n).encode()) > 0
    r = _crypto.BN_check_prime(bn, _ctx, None)
    _crypto.BN_free(bn)
    if r < 0:
        raise RuntimeError("BN_check_prime がエラー")
    return r == 1


def bpsw_guard(f):
    def g(n):
        if n < 2:
            return False
        if n % 2 == 0:  # gmpy2.is_*_prp は偶数で ValueError、n=2 は素数扱いにしない
            return n == 2
        return f(n)
    return g


TESTERS = {
    "gmpy2_prime": lambda n: gmpy2.is_prime(n),
    "gmpy2_bpsw": bpsw_guard(gmpy2.is_bpsw_prp),
    "gmpy2_sbpsw": bpsw_guard(gmpy2.is_strong_bpsw_prp),
    "sympy": sympy.isprime,
    "openssl": openssl_prime,
}


def run(n):
    out = []
    for f in TESTERS.values():
        r = f(n)
        out.append("-" if r is None else ("1" if r else "0"))
    return out


def corpus(path):
    print("cat\ttruth\tbits\tn\t" + "\t".join(TESTERS))
    for line in open(path):
        cat, truth, ns, _ = line.rstrip("\n").split("\t")
        n = int(ns)
        print("\t".join([cat, truth, str(n.bit_length()), ns[:40]] + run(n)), flush=True)


def read_windows(path):
    wins = []
    for line in open(path):
        if line.startswith("W "):
            _, lo, hi = line.split()
            wins.append((int(lo), int(hi), set()))
        else:
            wins[-1][2].add(int(line))
    return wins


def windows(path):
    for lo, hi, primes in read_windows(path):
        bad = {t: [] for t in TESTERS}
        for n in range(lo, hi):
            truth = n in primes
            for t, f in TESTERS.items():
                r = f(n)
                if r is not None and bool(r) != truth:
                    bad[t].append(n)
        print(f"窓 [{lo}, {hi}): 素数 {len(primes)} 個")
        for t, b in bad.items():
            print(f"  {t:12} 食い違い {len(b)} 件 {b[:5]}")


if __name__ == "__main__":
    {"corpus": corpus, "windows": windows}[sys.argv[1]](sys.argv[2])
