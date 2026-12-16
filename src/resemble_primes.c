
#include <stdio.h>
#include <gmp.h>
#include <sys/random.h>
#define RND_BUFFER_SIZE 2493

/** 下位3584ビットが共通な4096bit素数ペアを探すわよ！！ */
int main(int argc, char *argv[]) {
  mpz_t prime_p, prime_q, prime_p_min, prime_p_max, prime_p_window, head, body, head_min, head_max, head_window, tmp;
  mpz_inits(prime_p, prime_q, prime_p_min, prime_p_max, prime_p_window, head, body, head_min, head_max, head_window, tmp, NULL);
  // prime_p レンジ設定
  mpz_set_ui(prime_p_min, 1);
  mpz_mul_2exp(prime_p_min, prime_p_min, 4095);
  mpz_set_ui(prime_p_max, 1);
  mpz_mul_2exp(prime_p_max, prime_p_max, 4096);
  mpz_sub(prime_p_window, prime_p_max, prime_p_min);
  fprintf(stderr, "prime p レンジ設定\n");
  // 乱数初期化
  mpz_t seed;
  mpz_init(seed);
  gmp_randstate_t state;
  gmp_randinit_default(state);
  unsigned char buffer[RND_BUFFER_SIZE];
  getrandom(buffer, RND_BUFFER_SIZE, GRND_NONBLOCK);
  //gmp_randclear(state);
  mpz_import(seed, RND_BUFFER_SIZE, 1, 1, 0, 0, buffer);
  gmp_randseed(state, seed);
  mpz_clear(seed);
  fprintf(stderr, "乱数初期化\n");
  // prime_p 初期値作成
  mpz_urandomm(prime_p, state, prime_p_window);
  mpz_add(prime_p, prime_p, prime_p_min);
  fprintf(stderr, "prime p 初期値作成\n");
  // prime_p 素数探索
  mpz_nextprime(prime_p, prime_p);
  fprintf(stderr, "prime p 素数探索\n");
  // head レンジ設定
  mpz_set_ui(head_min, 1);
  mpz_mul_2exp(head_min, head_min, 511);
  mpz_set_ui(head_max, 1);
  mpz_mul_2exp(head_max, head_max, 512);
  mpz_sub(head_window, head_max, head_min);
  fprintf(stderr, "head レンジ設定\n");
  // head 初期値作成
  mpz_urandomm(head, state, head_window);
  mpz_add(head, head, head_min);
  fprintf(stderr, "head 初期値作成\n");
  // mpz_fdiv_q_2exp(head, prime_p, 3584);
  // prime_p 下位3584bit取り出し
  gmp_fprintf(stderr, "body: %Zu\n", body);
  gmp_fprintf(stderr, "prime_p: %Zu\n", prime_p);
  mpz_fdiv_r_2exp(body, prime_p, 3584);
  fprintf(stderr, "body 取り出し\n");

  while (1) {
    // headとbodyを結合する
    mpz_mul_2exp(tmp, head, 3584);
    mpz_add(prime_q, tmp, body);
    fprintf(stderr, "prime q 結合\n");
    // prime_q 素数判定
    if (mpz_probab_prime_p(prime_q, 24) != 0) {
      break;
    }
    // 失敗しました
    fprintf(stderr, "prime q is not prime\n");
    mpz_add_ui(head, head, 1);
  }
  fprintf(stderr, "prime q 発見しますた！\n");
  gmp_printf("%Zu\n", prime_p);
  gmp_printf("%Zu\n", prime_q);
  gmp_fprintf(stderr, "%Zx\n", prime_p);
  gmp_fprintf(stderr, "%Zx\n", prime_q);
  return 0;
}
