#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h"

int
main(int argc, char *argv[])
{
  char *args[MAXARG];
  char line[1024];
  int n = 0;
  
  // 复制命令行参数
  for(int i = 1; i < argc; i++){
    args[n++] = argv[i];
  }
  
  // 读取标准输入
  int i = 0;
  while(read(0, &line[i], 1) == 1){
    if(line[i] == '\n'){
      line[i] = 0;
      if(i > 0){
        args[n] = line;
        args[n+1] = 0;
        
        int pid = fork();
        if(pid < 0){
          fprintf(2, "xargs: fork failed\n");
          exit(1);
        }
        
        if(pid == 0){
          exec(args[0], args);
          fprintf(2, "xargs: exec %s failed\n", args[0]);
          exit(1);
        } else {
          wait(0);
        }
      }
      i = 0;
    } else {
      i++;
    }
  }
  
  exit(0);
}
