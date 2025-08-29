#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

void
prime(int p[2])
{
  int n;
  close(p[1]);  // 关闭写端
  
  if(read(p[0], &n, 4) != 4){
    close(p[0]);
    exit(0);
  }
  
  printf("prime %d\n", n);
  
  int p2[2];
  if(pipe(p2) < 0){
    fprintf(2, "pipe failed\n");
    exit(1);
  }
  
  int pid = fork();
  if(pid < 0){
    fprintf(2, "fork failed\n");
    exit(1);
  }
  
  if(pid == 0){
    prime(p2);
  } else {
    close(p2[0]);
    int m;
    while(read(p[0], &m, 4) == 4){
      if(m % n != 0){
        write(p2[1], &m, 4);
      }
    }
    close(p[0]);
    close(p2[1]);
    wait(0);
    exit(0);
  }
}

int
main(int argc, char *argv[])
{
  int p[2];
  if(pipe(p) < 0){
    fprintf(2, "pipe failed\n");
    exit(1);
  }
  
  int pid = fork();
  if(pid < 0){
    fprintf(2, "fork failed\n");
    exit(1);
  }
  
  if(pid == 0){
    prime(p);
  } else {
    close(p[0]);
    for(int i = 2; i <= 35; i++){
      write(p[1], &i, 4);
    }
    close(p[1]);
    wait(0);
    exit(0);
  }

  return 0;
}
