#!/usr/bin/env python3
"""1次式の族の恒等式を数値で探す(linear_families.py のグレブナー基底が重い k 向け)。

f_j(x) = 1 - 2 (x - θ_j) / (ρ_j - θ_j)  (f_j(θ_j) = 1, f_j(ρ_j) = -1)
条件: 各 i について ∏_{j≠i} f_j(θ_i) = 1、∏_{j≠i} f_j(ρ_i) = 1。
アフィン変換の自由度で θ_1 = 0, ρ_1 = 1 とする。式 2k 本、未知数 2k-2 個。

多数の初期値から最小二乗法を回し、残差がほぼ 0 の解を集める。
f_i が重複する解(同じ素因数の2乗)と、θ_j = ρ_j に近い退化解は別に数える。

使い方: linear_numeric.py <k> [試行回数]
"""
import sys

import numpy as np
from scipy.optimize import least_squares

k = int(sys.argv[1])
trials = int(sys.argv[2]) if len(sys.argv) > 2 else 20000
rng = np.random.default_rng(1214 + k)


def unpack(x):
    th = np.concatenate([[0.0], x[: k - 1]])
    rh = np.concatenate([[1.0], x[k - 1:]])
    return th, rh


def fvals(th, rh, x):
    return 1 - 2 * (x - th) / (rh - th)


def resid(x):
    th, rh = unpack(x)
    r = []
    for i in range(k):
        for pt in (th[i], rh[i]):
            v = fvals(th, rh, pt)
            v = np.delete(v, i)
            r.append(np.prod(v) - 1)
    return np.array(r)


sols = []
for _ in range(trials):
    x0 = rng.normal(0, 3, 2 * (k - 1))
    try:
        res = least_squares(resid, x0, xtol=1e-15, ftol=1e-15, gtol=1e-15, max_nfev=2000)
    except Exception:
        continue
    if not np.all(np.isfinite(res.x)) or np.max(np.abs(resid(res.x))) > 1e-10:
        continue
    th, rh = unpack(res.x)
    if np.min(np.abs(rh - th)) < 1e-6 or np.max(np.abs(res.x)) > 1e6:
        continue
    # f_j を (傾き, 切片) で表し、重複を調べる
    slope = -2 / (rh - th)
    icpt = 1 + 2 * th / (rh - th)
    lines = sorted(zip(np.round(slope, 8), np.round(icpt, 8)))
    dup = len(set(lines)) < k
    key = tuple(lines)
    if all(np.max(np.abs(np.array(key) - np.array(s[0]))) > 1e-6 for s in sols):
        sols.append((key, dup))

print(f"k={k}: 試行 {trials}、異なる解 {len(sols)} 個(f の重複なし {sum(not d for _, d in sols)} 個)")
for key, dup in sols[:20]:
    print("  重複あり" if dup else "  重複なし", [(float(a), float(b)) for a, b in key])
