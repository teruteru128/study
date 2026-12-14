/*
 * gen_small.c: 2^32 未満の奇数を総当たりして、素数判定をすり抜ける合成数を列挙する。
 *
 *   spsp2   底2の強擬素数(Miller-Rabin 底2を通る合成数)
 *   psp2    底2のフェルマー擬素数のうち、強擬素数でないもの
 *   slpsp   強Lucas擬素数(Selfridge の方法A: D = 5, -7, 9, ...、P = 1、Q = (1-D)/4)
 *   lpsp    Lucas擬素数(同じ D, P, Q で U_{n+1} ≡ 0)のうち、強Lucas擬素数でないもの
 *   eslpsp  超強Lucas擬素数(Q = 1、P = 3, 4, 5, ... で (P^2-4 / n) = -1 の最初の P)
 *   aeslpsp ほぼ超強Lucas擬素数(同じ P、V だけを見る)のうち、超強でないもの
 *
 * 出力は「分類 n 最小の素因数」のタブ区切り。素数はエラトステネスの篩で除き、当たった合成数は
 * 試し割りで最小の素因数を求めて確かめる。
 * GMP などのライブラリは使わない(検査される側と独立にするため)。n < 2^32 なので、
 * 32ビットの Montgomery 乗算(積は64ビットに収まる)で計算する。
 *
 * 使い方: gen_small <MRの上限> <Lucasの上限>   (どちらも 2^32 以下)
 */
#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  uint32_t n, ninv; /* ninv = n^{-1} mod 2^32 */
  uint32_t one;     /* R mod n */
} mont_t;

static void mont_init(mont_t *m, uint32_t n) {
  uint32_t x = n; /* n*x ≡ 1 mod 2^k を Newton 法で伸ばす */
  for (int i = 0; i < 5; i++) x *= 2 - n * x;
  m->n = n;
  m->ninv = x;
  m->one = (uint32_t)((((uint64_t)1) << 32) % n);
}

/* t < n * 2^32 に対して t * 2^-32 mod n */
static inline uint32_t redc(uint64_t t, const mont_t *m) {
  uint32_t q = (uint32_t)t * m->ninv;
  uint64_t qn = (uint64_t)q * m->n;
  uint32_t th = (uint32_t)(t >> 32), qh = (uint32_t)(qn >> 32);
  return th >= qh ? th - qh : th - qh + m->n;
}
static inline uint32_t mmul(uint32_t a, uint32_t b, const mont_t *m) {
  return redc((uint64_t)a * b, m);
}
static inline uint32_t to_mont(uint64_t a, const mont_t *m) {
  return (uint32_t)(((a % m->n) << 32) % m->n);
}
static inline uint32_t madd(uint32_t a, uint32_t b, const mont_t *m) {
  uint64_t s = (uint64_t)a + b;
  return (uint32_t)(s >= m->n ? s - m->n : s);
}
static inline uint32_t msub(uint32_t a, uint32_t b, const mont_t *m) {
  return a >= b ? a - b : (uint32_t)((uint64_t)a + m->n - b);
}
static inline uint32_t mhalf(uint32_t a, const mont_t *m) {
  return (a & 1) ? (uint32_t)(((uint64_t)a + m->n) >> 1) : a >> 1;
}

static uint32_t smallest_factor(uint32_t n) {
  if (n % 2 == 0) return 2;
  for (uint32_t p = 3; (uint64_t)p * p <= n; p += 2)
    if (n % p == 0) return p;
  return n;
}

/* ヤコビ記号 (a/n)、n は正の奇数 */
static int jacobi(int64_t a, uint32_t n) {
  int64_t aa = a % (int64_t)n;
  if (aa < 0) aa += n;
  uint32_t x = (uint32_t)aa, y = n;
  int t = 1;
  while (x) {
    while ((x & 1) == 0) {
      x >>= 1;
      uint32_t r = y & 7;
      if (r == 3 || r == 5) t = -t;
    }
    uint32_t tmp = x;
    x = y;
    y = tmp;
    if ((x & 3) == 3 && (y & 3) == 3) t = -t;
    x %= y;
  }
  return y == 1 ? t : 0;
}

static int is_square(uint32_t n) {
  uint32_t r = (uint32_t)sqrt((double)n);
  while ((uint64_t)r * r > n) r--;
  while ((uint64_t)(r + 1) * (r + 1) <= n) r++;
  return (uint64_t)r * r == n;
}

/*
 * U_k, V_k, Q^k を k の2進展開で計算する(すべて Montgomery 形式)。
 * P, Q, D は通常の整数(負もあり)。
 */
static void lucas_uvq(uint32_t k, int64_t P, int64_t Q, int64_t D, const mont_t *m,
                      uint32_t *U, uint32_t *V, uint32_t *Qk) {
  uint32_t n = m->n;
  uint32_t mP = to_mont((uint64_t)((P % (int64_t)n + n) % n), m);
  uint32_t mQ = to_mont((uint64_t)((Q % (int64_t)n + n) % n), m);
  uint32_t mD = to_mont((uint64_t)((D % (int64_t)n + n) % n), m);
  uint32_t u = m->one, v = mP, q = mQ; /* U_1, V_1, Q^1 */
  int top = 31 - __builtin_clz(k);
  for (int i = top - 1; i >= 0; i--) {
    /* 2倍: U_2j = U_j V_j, V_2j = V_j^2 - 2 Q^j */
    u = mmul(u, v, m);
    v = msub(mmul(v, v, m), madd(q, q, m), m);
    q = mmul(q, q, m);
    if ((k >> i) & 1) {
      /* +1: U_{j+1} = (P U + V)/2, V_{j+1} = (D U + P V)/2 */
      uint32_t nu = mhalf(madd(mmul(mP, u, m), v, m), m);
      uint32_t nv = mhalf(madd(mmul(mD, u, m), mmul(mP, v, m), m), m);
      u = nu;
      v = nv;
      q = mmul(q, mQ, m);
    }
  }
  *U = u;
  *V = v;
  *Qk = q;
}

/* 戻り値: bit0 = Lucas擬素数(U_{n+1}≡0)、bit1 = 強Lucas擬素数 */
static int lucas_selfridge(uint32_t n, const mont_t *m) {
  if (is_square(n)) return 0;
  int64_t D = 5;
  for (;;) {
    int j = jacobi(D, n);
    if (j == -1) break;
    if (j == 0 && (uint64_t)(D < 0 ? -D : D) != n) return 0; /* 約数が見つかった */
    D = D > 0 ? -(D + 2) : -D + 2;
  }
  int64_t P = 1, Q = (1 - D) / 4;
  uint64_t np1 = (uint64_t)n + 1;
  int s = __builtin_ctzll(np1);
  uint32_t d = (uint32_t)(np1 >> s);
  uint32_t U, V, Qk;
  lucas_uvq(d, P, Q, D, m, &U, &V, &Qk);
  int strong = (U == 0 || V == 0);
  uint32_t prod = U; /* U_{n+1} = U_d * V_d * V_2d * ... * V_{d 2^{s-1}} */
  for (int r = 0; r < s; r++) {
    prod = mmul(prod, V, m);
    if (r > 0 && V == 0) strong = 1;
    if (r + 1 < s) {
      V = msub(mmul(V, V, m), madd(Qk, Qk, m), m);
      Qk = mmul(Qk, Qk, m);
    }
  }
  return (prod == 0) | (strong << 1);
}

/* 戻り値: bit0 = ほぼ超強Lucas擬素数、bit1 = 超強Lucas擬素数 */
static int lucas_extra_strong(uint32_t n, const mont_t *m) {
  if (is_square(n)) return 0;
  int64_t P = 3;
  for (;;) {
    int64_t D = P * P - 4;
    int j = jacobi(D, n);
    if (j == -1) break;
    if (j == 0 && (uint64_t)D % n != 0) return 0;
    if (j == 0) return 0; /* n | D: n が小さすぎる */
    P++;
  }
  int64_t D = P * P - 4;
  uint64_t np1 = (uint64_t)n + 1; /* (D/n) = -1 なので n - (D/n) = n + 1 */
  int s = __builtin_ctzll(np1);
  uint32_t d = (uint32_t)(np1 >> s);
  uint32_t U, V, Qk;
  lucas_uvq(d, P, 1, D, m, &U, &V, &Qk);
  uint32_t two = madd(m->one, m->one, m), mtwo = msub(0, two, m);
  int es = 0, aes = 0;
  if (V == two || V == mtwo) {
    aes = 1;
    if (U == 0) es = 1;
  }
  /* V_{d 2^r} ≡ 0 (0 <= r < s-1) */
  for (int r = 0; r < s - 1; r++) {
    if (V == 0) es = aes = 1;
    V = msub(mmul(V, V, m), two, m); /* Q = 1 なので V_2j = V_j^2 - 2 */
  }
  return aes | (es << 1);
}

/* 奇数 n の合成数フラグ(ビット (n-1)/2)。2^32 までで 256MB */
static uint8_t *composite_bits;
static void sieve(uint64_t lim) {
  uint64_t nbits = lim / 2 + 1;
  composite_bits = calloc(nbits / 8 + 1, 1);
  if (!composite_bits) { perror("calloc"); exit(1); }
  for (uint64_t p = 3; p * p < lim; p += 2) {
    if (composite_bits[(p >> 1) >> 3] & (1u << ((p >> 1) & 7))) continue;
    for (uint64_t q = p * p; q < lim; q += 2 * p)
      composite_bits[(q >> 1) >> 3] |= (uint8_t)(1u << ((q >> 1) & 7));
  }
}
static inline int is_composite_odd(uint64_t n) {
  return (composite_bits[(n >> 1) >> 3] >> ((n >> 1) & 7)) & 1;
}

int main(int argc, char **argv) {
  if (argc != 3) {
    fprintf(stderr, "usage: %s <MRの上限> <Lucasの上限>\n", argv[0]);
    return 2;
  }
  uint64_t mr_lim = strtoull(argv[1], NULL, 0), lu_lim = strtoull(argv[2], NULL, 0);
  uint64_t lim = mr_lim > lu_lim ? mr_lim : lu_lim;
  if (lim > (1ull << 32)) {
    fprintf(stderr, "上限は 2^32 まで\n");
    return 2;
  }
  sieve(lim);
  uint64_t cnt[6] = {0};
  for (uint64_t nn = 5; nn < lim; nn += 2) {
    if (!is_composite_odd(nn)) continue; /* 素数はどの判定も通るので飛ばす */
    uint32_t n = (uint32_t)nn;
    mont_t m;
    mont_init(&m, n);
    int spsp = 0, psp = 0;
    if (nn < mr_lim) {
      uint32_t nm1 = n - 1;
      int s = __builtin_ctz(nm1);
      uint32_t d = nm1 >> s;
      uint32_t x = m.one, b = to_mont(2, &m);
      for (uint32_t e = d; e; e >>= 1) {
        if (e & 1) x = mmul(x, b, &m);
        b = mmul(b, b, &m);
      }
      uint32_t mone = n - m.one;
      spsp = (x == m.one || x == mone);
      for (int r = 0; r < s; r++) {
        if (r > 0 && x == mone) spsp = 1;
        x = mmul(x, x, &m);
      }
      psp = (x == m.one);
    }
    int lu = 0, es = 0;
    if (nn < lu_lim) {
      lu = lucas_selfridge(n, &m);
      es = lucas_extra_strong(n, &m);
    }
    if (!(psp | spsp | lu | es)) continue;
    uint32_t f = smallest_factor(n);
    if (f == n) { fprintf(stderr, "篩と試し割りが食い違う: %u\n", n); return 1; }
    if (spsp) printf("spsp2\t%u\t%u\n", n, f), cnt[0]++;
    else if (psp) printf("psp2\t%u\t%u\n", n, f), cnt[1]++;
    if (lu & 2) printf("slpsp\t%u\t%u\n", n, f), cnt[2]++;
    else if (lu & 1) printf("lpsp\t%u\t%u\n", n, f), cnt[3]++;
    if (es & 2) printf("eslpsp\t%u\t%u\n", n, f), cnt[4]++;
    else if (es & 1) printf("aeslpsp\t%u\t%u\n", n, f), cnt[5]++;
  }
  fprintf(stderr,
          "spsp2=%" PRIu64 " psp2(強でない)=%" PRIu64 " slpsp=%" PRIu64 " lpsp(強でない)=%" PRIu64
          " eslpsp=%" PRIu64 " aeslpsp(超強でない)=%" PRIu64 "\n",
          cnt[0], cnt[1], cnt[2], cnt[3], cnt[4], cnt[5]);
  return 0;
}
