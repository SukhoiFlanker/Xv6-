#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[]) // argc 是参数的个数，argv 是一个字符串数组，包含了所有的参数
{
  int i;
  // 从 argv[1] 开始，依次输出每个参数，参数之间用空格分隔，最后输出一个换行符
  for(i = 1; i < argc; i++){
    write(1, argv[i], strlen(argv[i])); // write 系统调用，参数 1 表示标准输出，参数 2 是要写入的数据，参数 3 是数据的长度
    if(i + 1 < argc){
      write(1, " ", 1); // 如果不是最后一个参数，输出一个空格
    } else {
      write(1, "\n", 1); // 如果是最后一个参数，输出一个换行符
    }
  }
  exit(0);
}

// 这个程序的功能是模拟 Unix 系统中的 echo 命令，输出用户输入的参数。
// 它使用了 write 系统调用来输出数据，并且通过循环来处理所有的参数。
// 最后调用 exit(0) 来正常退出程序。
