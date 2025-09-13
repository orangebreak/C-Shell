#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

int
main(void)
{
  char buf[100];
  int initial_readcount, final_readcount;
  int fd;

  initial_readcount = getreadcount();
  printf("Initial read count: %d\n", initial_readcount);

  fd = open("README", O_RDONLY);
  if(fd < 0){
    printf("readcount: cannot open README\n");
    exit(1);
  }

  if(read(fd, buf, sizeof(buf)) < 0){
    printf("readcount: read failed\n");
    exit(1);
  }

  final_readcount = getreadcount();
  printf("Final read count: %d\n", final_readcount);

  if(final_readcount - initial_readcount == 100){
    printf("readcount test: OK\n");
  } else {
    printf("readcount test: FAILED\n");
  }

  close(fd);
  exit(0);
}