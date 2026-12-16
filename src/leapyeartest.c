
#include "timeutil.h"
#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

int main(int argc, char const *argv[]) {
  if (argc >= 2 && strcmp(argv[1], "--setlocale") == 0) {
    setlocale(LC_ALL, "");
  }
  printf("%s\n", setlocale(LC_ALL, NULL));
  char buf[BUFSIZ];
  struct tm nigatsu;
  struct tm sangatsu;
  time_t t;
  int year = 2027;
  while (1) {
    nigatsu.tm_sec = 0;
    nigatsu.tm_min = 0;
    nigatsu.tm_hour = 0;
    nigatsu.tm_mday = 13;
    nigatsu.tm_mon = 1;
    nigatsu.tm_year = year - 1900;
    nigatsu.tm_wday = 0;
    nigatsu.tm_yday = 0;
    nigatsu.tm_isdst = 0;
    sangatsu.tm_sec = 0;
    sangatsu.tm_min = 0;
    sangatsu.tm_hour = 0;
    sangatsu.tm_mday = 13;
    sangatsu.tm_mon = 2;
    sangatsu.tm_year = year - 1900;
    sangatsu.tm_wday = 0;
    sangatsu.tm_yday = 0;
    sangatsu.tm_isdst = 0;
    mktime(&nigatsu);
    mktime(&sangatsu);
    if (nigatsu.tm_wday == 5 && sangatsu.tm_wday == 5) {
      break;
    }
    year++;
  }
  strftime(buf, BUFSIZ, "%EC/%Ey/%Ec/%X/%EX/%p", &nigatsu);
  printf("%s\n", buf);
  strftime(buf, BUFSIZ, "%EC/%Ey/%Ec/%X/%EX/%p", &sangatsu);
  printf("%s\n", buf);
  strftime(buf, BUFSIZ, "%FT%T%z", &sangatsu);
  printf("%s, %d\n", buf, tmcomp(&nigatsu, &sangatsu));
  // setlocale(3) を呼び出すかどうかで挙動が変わる
  strftime(buf, BUFSIZ, "%Ex %EX %z", &sangatsu);
  printf("%s\n", buf);
  t = time(NULL);
  localtime_r(&t, &sangatsu);
  strftime(buf, BUFSIZ, "%EC/%Ey/%Ec/%X/%EX/%p", &sangatsu);
  printf("%s\n", buf);
  return 0;
}
