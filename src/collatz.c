
#include <gmp.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 1876504603688299099658973231817963106254367041152068849262866981445538337822744667958337799017384833457159025204532672749206775149026277
/**
 * コラッツの問題、何百桁級でもなんか変な噛み合い方しませんかね
 * */
int main(int argc, char *argv[]) {
  if (argc < 2) {
    fprintf(stderr, "%s <num>\n", argv[0]);
    return 1;
  }

  mpz_t n, q;
  size_t count = 0;
  char buf[16];
  mpz_init_set_str(n, argv[1], 10);
  mpz_init(q);

  for (size_t i = 0; ; i++) {
    count=0;
    mpz_add_ui(q, n, i);
    while (mpz_cmp_ui(q, 1) > 0) {
      if (mpz_odd_p(q)) {
        mpz_mul_ui(q, q, 3);
        mpz_add_ui(q, q, 1);
      } else {
        mpz_fdiv_q_2exp(q, q, 1);
      }
      count++;
      // printf("%zu, %zu\n", count + 1, mpz_sizeinbase(q, 10));
    }
    printf("N+%zu: %zu\n", i, count);
  }
  mpz_clears(n, q, NULL);

  return 0;
}
