\\ PARI/GP の ispseudoprime(BPSW)と isprime(証明つき)を検査する。
\\ 入力は1行1数の nums.txt、出力は1行1数で「ispseudoprime isprime」(isprime を省いたら -)。
\\ isprime は、素数だと大きい数で時間がかかる(APRCL/ECPP)ので、1300ビットを超えたら
\\ ispseudoprime が合成数と答えたものだけで呼ぶ(合成数なら BPSW の段階ですぐ終わる)。
\\ 使い方: gp -q check_gp.gp < /dev/null   (環境変数 NUMS と OUT でファイルを指定)
{
  my(v = readvec(getenv("NUMS")), out = getenv("OUT"));
  for (i = 1, #v,
    my(n = v[i], ps = ispseudoprime(n), pr);
    pr = if (#binary(n) <= 1300 || !ps, Str(isprime(n) != 0), "-");
    write(out, Str(ps != 0, " ", pr)));
}
quit
