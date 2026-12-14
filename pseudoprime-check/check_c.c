/*
 * check_c.c: C から呼べる素数判定の実装を、コーパスと連続した区間で検査する。
 *
 *   gmp15        mpz_probab_prime_p(n, 15)  GMP 6.2 以降、reps <= 24 なら BPSW だけ
 *   gmp50        mpz_probab_prime_p(n, 50)  BPSW + 無作為な底の MR 26 回
 *   flint_prp    fmpz_is_probabprime
 *   flint_prime  fmpz_is_prime(証明つき)
 *   flint_n      n_is_prime(n < 2^64)
 *   flint_nprp   n_is_probabprime(n < 2^64)
 *   cm           cm_nt_is_prime(CM 0.4.4。3000ビット以上は底2の MR だけ)
 *   mr2fs        study の mr2fs_strong_base2(底2の強い判定。1024ビット以上で64の倍数のビット数だけ)
 *   ref2         mpz_powm で書いた底2の強い判定(底2だけの実装の比較用)
 *   own64        src/fiblucas_tf.c の is_prime64(前提は n < 2^63)
 *   own64_oob    同じ関数を前提の外(2^63 <= n < 2^64)で呼んだもの
 *
 * 使い方:
 *   check_c corpus <corpus.tsv>          1行1数で結果を出す(summary.py で集計)
 *   check_c windows <windows.txt>        連続区間の全整数を篩の正解と突き合わせ、
 *                                       正解を windows.txt に書き出す(他の言語の検査で使う)
 */
#include <dlfcn.h>
#include <gmp.h> /* flint より先に読まないと fmpz_set_mpz が宣言されない */
#include <flint/fmpz.h>
#include <flint/ulong_extras.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 自作の is_prime64 を、そのファイルごと取り込む(main は名前を変えて使わない) */
#define main fiblucas_tf_main
#include "../src/fiblucas_tf.c"
#undef main

int cm_nt_is_prime(mpz_srcptr n); /* libcm が公開している(ヘッダには無い) */

typedef unsigned __int128 u128;

static int (*p_mr2fs_available)(void);
static int (*p_mr2fs_strong_base2)(mpz_srcptr);

#define MR2FS_SO "/home/teruteru/Documents/Projects/teruteru128/study/build-Release/src/libmr2fs.so.1.0.0"

static void load_mr2fs(void) {
  void *h = dlopen(MR2FS_SO, RTLD_NOW);
  if (!h) {
    fprintf(stderr, "mr2fs を読み込めない: %s\n", dlerror());
    return;
  }
  p_mr2fs_available = (int (*)(void))dlsym(h, "mr2fs_available");
  p_mr2fs_strong_base2 = (int (*)(mpz_srcptr))dlsym(h, "mr2fs_strong_base2");
  if (!p_mr2fs_available || !p_mr2fs_available()) p_mr2fs_strong_base2 = NULL;
  fprintf(stderr, "mr2fs: %s\n", p_mr2fs_strong_base2 ? "有効" : "無効");
}

static int ref_strong2(const mpz_t n) {
  if (mpz_cmp_ui(n, 2) < 0) return 0;
  if (mpz_even_p(n)) return mpz_cmp_ui(n, 2) == 0;
  if (mpz_cmp_ui(n, 3) == 0) return 1;
  mpz_t d, x, nm1;
  mpz_inits(d, x, nm1, NULL);
  mpz_sub_ui(nm1, n, 1);
  mp_bitcnt_t s = mpz_scan1(nm1, 0);
  mpz_tdiv_q_2exp(d, nm1, s);
  mpz_set_ui(x, 2);
  mpz_powm(x, x, d, n);
  int ok = mpz_cmp_ui(x, 1) == 0 || mpz_cmp(x, nm1) == 0;
  for (mp_bitcnt_t r = 1; r < s && !ok; r++) {
    mpz_powm_ui(x, x, 2, n);
    ok = mpz_cmp(x, nm1) == 0;
  }
  mpz_clears(d, x, nm1, NULL);
  return ok;
}

enum { T_GMP15, T_GMP50, T_FPRP, T_FPRIME, T_FN, T_FNPRP, T_CM, T_MR2FS, T_REF2, T_OWN64, T_OWN64OOB, NT };
static const char *tname[NT] = {"gmp15", "gmp50", "flint_prp", "flint_prime", "flint_n", "flint_nprp",
                                "cm", "mr2fs", "ref2", "own64", "own64_oob"};

/* res[i] = 1(素数と判定)、0(合成数)、-1(対象外) */
static void run_all(const mpz_t n, int res[NT], int do_prove) {
  fmpz_t f;
  fmpz_init(f);
  fmpz_set_mpz(f, n);
  for (int i = 0; i < NT; i++) res[i] = -1;
  res[T_GMP15] = mpz_probab_prime_p(n, 15) > 0;
  res[T_GMP50] = mpz_probab_prime_p(n, 50) > 0;
  res[T_FPRP] = fmpz_is_probabprime(f) != 0;
  if (do_prove) res[T_FPRIME] = fmpz_is_prime(f) == 1;
  int pos = mpz_sgn(n) > 0;
  if (pos && mpz_sizeinbase(n, 2) <= 64) {
    ulong u = mpz_get_ui(n);
    res[T_FN] = n_is_prime(u) != 0;
    res[T_FNPRP] = n_is_probabprime(u) != 0;
    if (u < (1ull << 63))
      res[T_OWN64] = is_prime64(u);
    else
      res[T_OWN64OOB] = is_prime64(u);
  }
  if (pos && mpz_odd_p(n)) res[T_CM] = cm_nt_is_prime(n) != 0;
  if (p_mr2fs_strong_base2 && pos) {
    int r = p_mr2fs_strong_base2(n);
    res[T_MR2FS] = r < 0 ? -1 : r;
  }
  res[T_REF2] = ref_strong2(n);
  fmpz_clear(f);
}

static int corpus(const char *path) {
  FILE *fp = fopen(path, "r");
  if (!fp) {
    perror(path);
    return 1;
  }
  printf("cat\ttruth\tbits\tn");
  for (int i = 0; i < NT; i++) printf("\t%s", tname[i]);
  printf("\n");
  char *line = NULL;
  size_t cap = 0;
  mpz_t n;
  mpz_init(n);
  while (getline(&line, &cap, fp) > 0) {
    char *cat = strtok(line, "\t"), *truth = strtok(NULL, "\t"), *ns = strtok(NULL, "\t\n");
    if (!cat || !truth || !ns) continue;
    mpz_set_str(n, ns, 10);
    int res[NT];
    size_t bits = mpz_sizeinbase(n, 2);
    run_all(n, res, 1);
    printf("%s\t%s\t%zu\t%.40s", cat, truth, bits, ns);
    for (int i = 0; i < NT; i++) printf("\t%s", res[i] < 0 ? "-" : res[i] ? "1" : "0");
    printf("\n");
    fflush(stdout);
  }
  mpz_clear(n);
  free(line);
  fclose(fp);
  return 0;
}

/* ---- 連続区間 ---- */

static void mpz_set_u128(mpz_t z, u128 v) {
  mpz_set_ui(z, (unsigned long)(v >> 64));
  mpz_mul_2exp(z, z, 64);
  mpz_add_ui(z, z, (unsigned long)v);
}

static void u128_str(u128 v, char *buf) {
  mpz_t z;
  mpz_init(z);
  mpz_set_u128(z, v);
  mpz_get_str(buf, 10, z);
  mpz_clear(z);
}

static uint32_t *base_primes;
static size_t nbase;

static void make_base_primes(uint64_t lim) { /* lim 以下の素数(lim <= 2^32) */
  uint64_t nb = lim / 2 + 1;
  uint8_t *c = calloc(nb / 8 + 1, 1);
  for (uint64_t p = 3; p * p <= lim; p += 2)
    if (!((c[(p >> 1) >> 3] >> ((p >> 1) & 7)) & 1))
      for (uint64_t q = p * p; q <= lim; q += 2 * p) c[(q >> 1) >> 3] |= (uint8_t)(1u << ((q >> 1) & 7));
  size_t cnt = 1;
  for (uint64_t p = 3; p <= lim; p += 2) cnt += !((c[(p >> 1) >> 3] >> ((p >> 1) & 7)) & 1);
  base_primes = malloc(cnt * sizeof *base_primes);
  base_primes[nbase++] = 2;
  for (uint64_t p = 3; p <= lim; p += 2)
    if (!((c[(p >> 1) >> 3] >> ((p >> 1) & 7)) & 1)) base_primes[nbase++] = (uint32_t)p;
  free(c);
}

static int windows(const char *outpath) {
  static const struct {
    int e;          /* 中心 2^e(0 なら [0, 2^20)) */
    unsigned half;  /* 半幅 */
  } W[] = {{0, 0}, {32, 1u << 15}, {62, 1u << 15}, {63, 1u << 15}, {64, 1u << 15}};
  const int NW = sizeof W / sizeof W[0];
  make_base_primes(1ull << 32);
  fprintf(stderr, "篩の素数 %zu 個(2^32 まで)\n", nbase);
  FILE *out = fopen(outpath, "w");
  mpz_t z;
  mpz_init(z);
  char buf[64];
  for (int w = 0; w < NW; w++) {
    u128 lo, hi;
    if (W[w].e == 0)
      lo = 0, hi = 1u << 20;
    else
      lo = ((u128)1 << W[w].e) - W[w].half, hi = ((u128)1 << W[w].e) + W[w].half;
    size_t len = (size_t)(hi - lo);
    uint8_t *isp = malloc(len);
    memset(isp, 1, len);
    for (size_t i = 0; i < len; i++)
      if (lo + i < 2) isp[i] = 0;
    for (size_t k = 0; k < nbase; k++) {
      u128 p = base_primes[k];
      if (p * p >= hi) break;
      u128 start = (lo + p - 1) / p * p;
      if (start < p * p) start = p * p;
      for (u128 q = start; q < hi; q += p) isp[(size_t)(q - lo)] = 0;
    }
    char los[64], his[64];
    u128_str(lo, los);
    u128_str(hi, his);
    fprintf(out, "W %s %s\n", los, his);
    long nprime = 0, bad[NT] = {0}, tested[NT] = {0};
    for (size_t i = 0; i < len; i++) {
      u128 v = lo + i;
      if (isp[i]) {
        u128_str(v, buf);
        fprintf(out, "%s\n", buf);
        nprime++;
      }
      mpz_set_u128(z, v);
      int res[NT];
      run_all(z, res, 1);
      for (int t = 0; t < NT; t++) {
        if (res[t] < 0) continue;
        if (t == T_CM || t == T_MR2FS || t == T_REF2) continue; /* 底2だけの判定は別に見る */
        tested[t]++;
        if (res[t] != isp[i]) {
          if (bad[t] < 5) {
            u128_str(v, buf);
            printf("  食い違い %s n=%s 正解=%s 判定=%s\n", tname[t], buf, isp[i] ? "素数" : "合成数",
                   res[t] ? "素数" : "合成数");
          }
          bad[t]++;
        }
      }
    }
    printf("窓 [%s, %s): 素数 %ld 個\n", los, his, nprime);
    for (int t = 0; t < NT; t++)
      if (tested[t]) printf("  %-12s 検査 %8ld 件  食い違い %ld 件\n", tname[t], tested[t], bad[t]);
    fflush(stdout);
    free(isp);
  }
  mpz_clear(z);
  fclose(out);
  return 0;
}

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "usage: %s corpus <corpus.tsv> | windows <windows.txt>\n", argv[0]);
    return 2;
  }
  load_mr2fs();
  if (!strcmp(argv[1], "corpus")) return corpus(argv[2]);
  if (!strcmp(argv[1], "windows")) return windows(argv[2]);
  return 2;
}
