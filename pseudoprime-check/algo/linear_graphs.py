#!/usr/bin/env python3
"""1次式の族を、θ点(f=1)と ρ点(f=-1)の2部グラフとして全部調べる。

素因数 p_e(m) は辺 e = (θ_a, ρ_b) で、p_e(x) = 1 - 2 (x - θ_a) / (ρ_b - θ_a)。
n = F = ∏ p_e。条件(Q[m] の恒等式としての p-1 | n-1, p+1 | n+1)は
  すべての θ 点で F = 1、すべての ρ 点で F = -1
だけになる。グラフの同型類ごとに点の位置を未知数にして、最小二乗法で解を探す。
多重辺は同じ素因数の2乗なので除く(=単純グラフ)。孤立点は無い。

定数の素因数を掛けるハイブリッド型(n = C * ∏ p_e)は、第3引数に C を付ける。
C も未知数になり、式の過剰は2本から1本に減る。

使い方: linear_graphs.py <最大の辺数> [1グラフあたりの試行回数] [C]
"""
import sys

import networkx as nx
import numpy as np
from networkx.algorithms.isomorphism import categorical_node_match
from scipy.optimize import least_squares

KMAX = int(sys.argv[1])
TRIALS = int(sys.argv[2]) if len(sys.argv) > 2 else 300
WITH_C = len(sys.argv) > 3 and sys.argv[3] == "C"
rng = np.random.default_rng(20261214)
nm = categorical_node_match("side", None)


def grow(graphs):
    """辺を1本足した同型類を全部作る(既存の点どうし、新しい点を1つ、新しい点を2つ)"""
    out = []
    for g in graphs:
        th = [v for v, d in g.nodes(data=True) if d["side"] == "t"]
        rh = [v for v, d in g.nodes(data=True) if d["side"] == "r"]
        nt, nr = ("t", len(th)), ("r", len(rh))
        cands = [(a, b) for a in th + [nt] for b in rh + [nr]]
        for a, b in cands:
            if g.has_edge(a, b):
                continue
            h = g.copy()
            h.add_node(a, side="t")
            h.add_node(b, side="r")
            h.add_edge(a, b)
            if not any(nx.is_isomorphic(h, o, node_match=nm) for o in out):
                out.append(h)
    return out


def solve(g):
    th = sorted(v for v, d in g.nodes(data=True) if d["side"] == "t")
    rh = sorted(v for v, d in g.nodes(data=True) if d["side"] == "r")
    edges = [(th.index(a), rh.index(b)) for a, b in g.edges() if a[0] == "t"] + \
            [(th.index(b), rh.index(a)) for a, b in g.edges() if a[0] == "r"]
    u, v = len(th), len(rh)
    # 最初の辺の θ を 0、ρ を 1 に固定
    a0, b0 = edges[0]

    nc = 0  # C は消去する(最初の θ 点で F = 1 になるように決まる)

    def pos(x):
        T = np.insert(x[: u - 1], a0, 0.0)
        R = np.insert(x[u - 1: u + v - 2], b0, 1.0)
        return T, R

    def P(T, R, pts):
        val = np.ones_like(pts)
        for a, b in edges:
            val = val * (1 - 2 * (pts - T[a]) / (R[b] - T[a]))
        return val

    def Cof(T, R):
        return 1.0 / P(T, R, T[:1])[0] if WITH_C else 1.0

    def resid(x):
        T, R = pos(x)
        C = Cof(T, R)
        r = np.concatenate([C * P(T, R, T) - 1, C * P(T, R, R) + 1])
        return r[1:] if WITH_C else r  # C を消去した分、最初の式は自動で成り立つ

    found = []
    for _ in range(TRIALS):
        x0 = rng.normal(0, 2, u + v - 2 + nc)
        try:
            r = least_squares(resid, x0, xtol=1e-15, ftol=1e-15, gtol=1e-15, max_nfev=800 if WITH_C else 3000)
        except (ValueError, FloatingPointError):
            continue
        if not np.all(np.isfinite(r.x)) or np.max(np.abs(resid(r.x))) > 1e-11:
            continue
        T, R = pos(r.x)
        C = Cof(T, R)
        if WITH_C and (abs(abs(C) - 1) < 1e-6 or abs(C) < 1e-6 or abs(C) > 1e6):
            continue  # C = ±1 は定数の素因数が無いのと同じ
        allp = np.concatenate([T, R])
        gaps = np.abs(allp[:, None] - allp[None, :]) + np.eye(len(allp))
        if gaps.min() < 1e-6 or np.abs(allp).max() > 1e6:
            continue  # 点が重なった(グラフが潰れた)解は別のグラフで数える
        found.append((T, R, C))
    return edges, u, v, found


graphs = [nx.Graph()]
graphs[0].add_node(("t", 0), side="t")
graphs[0].add_node(("r", 0), side="r")
graphs[0].add_edge(("t", 0), ("r", 0))
with np.errstate(all="ignore"):
    for k in range(1, KMAX + 1):
        if k > 1:
            graphs = grow(graphs)
        nsol = 0
        for g in graphs:
            edges, u, v, found = solve(g)
            if found:
                nsol += 1
                T, R, C = found[0]
                print(f"  k={k} u={u} v={v} 辺={edges} 解 {len(found)} 回: θ={np.round(T, 6)} ρ={np.round(R, 6)} C={C:.6g}")
        print(f"k={k}: グラフ {len(graphs)} 個、解のあったグラフ {nsol} 個", flush=True)
