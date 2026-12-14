#!/usr/bin/env python3
"""外部プログラム(PARI/GP、PFGW)の素数判定を検査する(出力の形式は check_c と同じ)。

  pari_psp    ispseudoprime(n)(BPSW)
  pari_prime  isprime(n)(証明つき。1300ビットを超える素数では省く)
  pfgw        pfgw64 -f0 の底3フェルマーテスト(3-PRP なら 1)

使い方: check_ext.py corpus.tsv > res-ext.tsv
"""
import os
import re
import subprocess
import sys
import tempfile

PFGW = os.environ.get("PFGW", "/home/teruteru/Documents/Projects/openpfgw-code/pfgw64")
HERE = os.path.dirname(os.path.abspath(__file__))

rows = [line.rstrip("\n").split("\t") for line in open(sys.argv[1])]
nums = [r[2] for r in rows]

with tempfile.TemporaryDirectory() as tmp:
    nf = os.path.join(tmp, "nums.txt")
    with open(nf, "w") as f:
        f.write("\n".join(nums) + "\n")

    # PARI/GP
    of = os.path.join(tmp, "gp.txt")
    env = dict(os.environ, NUMS=nf, OUT=of)
    subprocess.run(["gp", "-q", "-s", "512M", os.path.join(HERE, "check_gp.gp")],
                   env=env, cwd=tmp, stdin=subprocess.DEVNULL, check=True)
    gp = [line.split() for line in open(of)]
    assert len(gp) == len(nums), (len(gp), len(nums))

    # PFGW(作業ディレクトリに pfgw.log などを書くので tmp で動かす)
    p = subprocess.run([PFGW, "-f0", "-N", "-Cquiet", nf], cwd=tmp, capture_output=True, text=True)
    res = re.findall(r" is (composite|\d+-PRP!|trivially prime!|prime!)", p.stdout)
    assert len(res) == len(nums), (len(res), len(nums), p.stdout[-500:])
    pf = ["0" if r == "composite" else "1" for r in res]

print("cat\ttruth\tbits\tn\tpari_psp\tpari_prime\tpfgw")
for r, g, q in zip(rows, gp, pf):
    print("\t".join([r[0], r[1], str(int(r[2]).bit_length()), r[2][:40], g[0], g[1], q]))
