
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "timeutil.h"
#include <locale.h>

int main(int argc, char const *argv[])
{
    if (argc >= 2 && strcmp(argv[1], "--setlocale") == 0)
    {
        setlocale(LC_ALL, "");
    }
    printf("%s\n", setlocale(LC_ALL, NULL));
    struct lconv *conv = localeconv();
    printf("decimal_point: %s\n", conv->decimal_point);
    printf("thousands_sep: %s\n", conv->thousands_sep);
    printf("grouping: %s\n", conv->grouping);
    printf("int_curr_symbol: %s\n", conv->int_curr_symbol);
    printf("currency_symbol: %s\n", conv->currency_symbol);
    printf("mon_decimal_point: %s\n", conv->mon_decimal_point);
    printf("mon_thousands_sep: %s\n", conv->mon_thousands_sep);
    printf("mon_grouping: %s\n", conv->mon_grouping);
    printf("positive_sign: %s\n", conv->positive_sign);
    printf("negative_sign: %s\n", conv->negative_sign);
    printf("frac_digits: %c\n", conv->frac_digits);
    printf("p_cs_precedes: %c\n", conv->p_cs_precedes);
    printf("p_sep_by_space: %c\n", conv->p_sep_by_space);
    printf("n_cs_precedes: %c\n", conv->n_cs_precedes);
    printf("p_sign_posn: %c\n", conv->p_sign_posn);
    printf("n_sign_posn: %c\n", conv->n_sign_posn);
    printf("int_p_cs_precedes: %c\n", conv->int_p_cs_precedes);
    printf("int_p_sep_by_space: %c\n", conv->int_p_sep_by_space);
    printf("int_n_cs_precedes: %c\n", conv->int_n_cs_precedes);
    printf("int_n_sep_by_space: %c\n", conv->int_n_sep_by_space);
    printf("int_p_sign_posn: %c\n", conv->int_p_sign_posn);
    printf("int_n_sign_posn: %c\n", conv->int_n_sign_posn);
    char buf[BUFSIZ];
    struct tm uruu1;
    uruu1.tm_sec = 0;
    uruu1.tm_min = 0;
    uruu1.tm_hour = 0;
    uruu1.tm_mday = 29;
    uruu1.tm_mon = 1;
    uruu1.tm_year = 2020 - 1900;
    uruu1.tm_wday = 0;
    uruu1.tm_yday = 0;
    uruu1.tm_isdst = 0;
    time_t t = mktime(&uruu1);
    struct tm uruu2;
    localtime_r(&t, &uruu2);
    strftime(buf, BUFSIZ, "%FT%T%z", &uruu2);
    printf("%s, %d\n", buf, tmcomp(&uruu1, &uruu2));
    // setlocale(3) を呼び出すかどうかで挙動が変わる
    strftime(buf, BUFSIZ, "%Ex %EX %z", &uruu2);
    printf("%s\n", buf);
    t = time(NULL);
    localtime_r(&t, &uruu2);
    strftime(buf, BUFSIZ, "%EC/%Ey/%Ec/%X/%EX/%p", &uruu2);
    printf("%s\n", buf);
    return 0;
}
