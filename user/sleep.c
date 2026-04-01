#include "kernel/types.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  char *s;
  int ticks;

  if(argc != 2){
    fprintf(2, "usage: sleep ticks\n");
    exit(1);
  }

  s = argv[1];
  if(*s == 0){
    fprintf(2, "usage: sleep ticks\n");
    exit(1);
  }

  for(; *s; s++){
    if(*s < '0' || *s > '9'){
      fprintf(2, "usage: sleep ticks\n");
      exit(1);
    }
  }

  ticks = atoi(argv[1]);
  pause(ticks);
  exit(0);
}
