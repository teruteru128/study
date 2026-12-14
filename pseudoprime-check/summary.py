#!/usr/bin/env python3
"""check_* の結果(1行1数、列が実装)を集計する。

表のセルは「素数と答えた数 / 判定した数」。合成数の分類で 0 でなければ誤判定
(底2だけの判定 ref2・mr2fs は、底2の強擬素数を通すのが正しい動作)。
素数の分類では、判定した数と同じでなければ素数を取りこぼしている。

使い方: summary.py res-c.tsv [res-py.tsv ...]
"""
import sys
from collections import defaultdict

BASE2_ONLY = {"ref2", "mr2fs"}

cells = defaultdict(lambda: [0, 0])  # (cat, tester) -> [素数と答えた, 判定した]
wrong = defaultdict(list)
cats, testers = {}, {}
ref2 = {}
mr2fs_diff = []
for path in sys.argv[1:]:
    with open(path) as f:
        head = f.readline().rstrip("\n").split("\t")
        for line in f:
            row = dict(zip(head, line.rstrip("\n").split("\t")))
            cat, truth = row["cat"], int(row["truth"])
            cats.setdefault(cat, truth)
            for t in head[4:]:
                v = row[t]
                if v == "-":
                    continue
                testers.setdefault(t, None)
                c = cells[(cat, t)]
                c[1] += 1
                c[0] += v == "1"
                if t not in BASE2_ONLY and int(v) != truth:
                    wrong[t].append((cat, row["bits"], row["n"], truth))
            if row.get("mr2fs", "-") != "-" and row["mr2fs"] != row["ref2"]:
                mr2fs_diff.append((cat, row["bits"], row["n"]))

tl = list(testers)
w = max(len(c) for c in cats) + 2
print("分類".ljust(w - 2) + "正解 " + " ".join(t.rjust(11) for t in tl))
for cat, truth in cats.items():
    cols = []
    for t in tl:
        p, n = cells[(cat, t)]
        cols.append(f"{p}/{n}".rjust(11) if n else "-".rjust(11))
    print(cat.ljust(w) + ("素数" if truth else "合成") + " " + " ".join(cols))
print()
for t in tl:
    if t in BASE2_ONLY:
        continue
    ws = wrong.get(t, [])
    fp = [x for x in ws if x[3] == 0]
    fn = [x for x in ws if x[3] == 1]
    print(f"{t}: 合成数を素数と判定 {len(fp)} 件、素数を合成数と判定 {len(fn)} 件")
    for cat, bits, n, truth in ws[:8]:
        print(f"    {cat} {bits}ビット n={n}{'...' if len(n) >= 40 else ''}")
print(f"mr2fs と ref2 の食い違い: {len(mr2fs_diff)} 件", mr2fs_diff[:5])
