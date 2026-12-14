#!/bin/bash
# 素数判定の実装の検査を、最初から全部やり直す。1スレッド・nice 19 で、合計30分前後
# (大半は gen_small の 2^32 までの総当たり)。結果は results/ に書く。
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p results

gcc -O2 -march=native -Wall -Wextra -o gen_small gen_small.c -lm
gcc -O2 -Wall -Wno-unused-function -o check_c check_c.c -I/usr/local/include -L/usr/local/lib \
  -Wl,-rpath,/usr/local/lib -lcm -lflint -lgmp -ldl

N="nice -n 19"
[ -s results/small-2p32.tsv ] || $N ./gen_small 0x100000000 0x100000000 > results/small-2p32.tsv 2> results/small-2p32.log
$N python3 gen_corpus.py results/small-2p32.tsv > results/corpus.tsv
$N ./check_c corpus results/corpus.tsv > results/res-c.tsv
$N python3 check_py.py corpus results/corpus.tsv > results/res-py.tsv
$N python3 check_ext.py results/corpus.tsv > results/res-ext.tsv
$N java Check.java corpus results/corpus.tsv > results/res-java.tsv
python3 summary.py results/res-c.tsv results/res-py.tsv results/res-ext.tsv results/res-java.tsv > results/summary.txt

# 連続した区間(2^20 未満と、2^32・2^62・2^63・2^64 の前後)
$N ./check_c windows results/windows.txt > results/windows-c.txt
$N python3 check_py.py windows results/windows.txt > results/windows-py.txt
$N java Check.java windows results/windows.txt > results/windows-java.txt
cat results/summary.txt
