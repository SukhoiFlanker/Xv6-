#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"


char sep[] = {' ', '-', '\r', '\t', '\n', '.', '/', ',', '\0'};


int main(int argc, char* argv[])
{
  if (argc < 2) {
    fprintf(2, "usage: sixfive filename\n");
    exit(1);
  }
  for (int i = 1; i < argc; i++) {
    int fd = open(argv[i], O_RDONLY);
    if (fd < 0) {
      fprintf(2, "cannot open %s\n", argv[i]);
      exit(1);
    }
    char ch;
    int in_num = 1, valid = 0, num = 0;
    while (read(fd, &ch, 1) == 1) {
      if (ch <= '9' && ch >= '0' && in_num) num = num * 10 + ch - '0', valid = 1;
      else if (strchr(sep, ch) != 0) {
        in_num = 1;
        if (valid && (num % 6 == 0 || num % 5 == 0)) fprintf(1, "%d\n", num);
        valid = 0, num = 0;
      }
      else in_num = 0, valid = 0, num = 0;
    }
    if (valid && (num % 6 == 0 || num % 5 == 0)) fprintf(1, "%d\n", num);
    close(fd);
  }
  exit(0);
}