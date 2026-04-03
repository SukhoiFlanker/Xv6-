// Shell.

#include "kernel/types.h"
#include "user/user.h"
#include "kernel/fcntl.h"

// Parsed command representation
#define EXEC  1
#define REDIR 2
#define PIPE  3
#define LIST  4
#define BACK  5

#define MAXARGS 10


struct cmd {
  int type;
}; // cmd 代表一个命令，包含一个类型字段 type，用于区分不同类型的命令。

struct execcmd {
  int type;
  char *argv[MAXARGS];
  char *eargv[MAXARGS];
}; 

struct redircmd {
  int type;
  struct cmd *cmd;
  char *file;
  char *efile;
  int mode;
  int fd;
};

struct pipecmd {
  int type;
  struct cmd *left;
  struct cmd *right;
};

struct listcmd {
  int type;
  struct cmd *left;
  struct cmd *right;
};

struct backcmd {
  int type;
  struct cmd *cmd;
};

int fork1(void);  // 创建一个新的进程，如果 fork 调用失败，则调用 panic 函数终止程序。
void panic(char*); // 输出错误信息并终止程序。
struct cmd *parsecmd(char*); // 解析用户输入的命令行字符串，返回一个指向 cmd 结构体的指针，表示解析后的命令。
void runcmd(struct cmd*) __attribute__((noreturn)); // 执行解析后的命令，永远不会返回。


void
runcmd(struct cmd *cmd)
{
  int p[2];
  struct backcmd *bcmd; 
  
  struct execcmd *ecmd; 
  
  struct listcmd *lcmd;
  
  struct pipecmd *pcmd;

  struct redircmd *rcmd;

  if(cmd == 0) exit(1);

  switch(cmd->type){
  default:
    panic("runcmd");

  case EXEC:
    ecmd = (struct execcmd*)cmd;
    if(ecmd->argv[0] == 0) exit(1);
    exec(ecmd->argv[0], ecmd->argv);
    fprintf(2, "exec %s failed\n", ecmd->argv[0]);
    break;

  case REDIR:
    rcmd = (struct redircmd*)cmd;
    close(rcmd->fd);
    if(open(rcmd->file, rcmd->mode) < 0){
      fprintf(2, "open %s failed\n", rcmd->file);
      exit(1);
    }
    runcmd(rcmd->cmd);
    break;

  case LIST:
    lcmd = (struct listcmd*)cmd;
    if(fork1() == 0)
      runcmd(lcmd->left);
    wait(0);
    runcmd(lcmd->right);
    break;

  case PIPE:
    pcmd = (struct pipecmd*)cmd;
    if(pipe(p) < 0)
      panic("pipe");
    if(fork1() == 0){
      close(1);
      dup(p[1]);
      close(p[0]);
      close(p[1]);
      runcmd(pcmd->left);
    }
    if(fork1() == 0){
      close(0);
      dup(p[0]);
      close(p[0]);
      close(p[1]);
      runcmd(pcmd->right);
    }
    close(p[0]);
    close(p[1]);
    wait(0);
    wait(0);
    break;

  case BACK:
    bcmd = (struct backcmd*)cmd;
    if(fork1() == 0)
      runcmd(bcmd->cmd);
    break;
  }
  exit(0);
}

int
getcmd(char *buf, int nbuf)
{
  write(2, "$ ", 2);
  memset(buf, 0, nbuf);
  gets(buf, nbuf);
  if(buf[0] == 0) // EOF
    return -1;
  return 0;
}

int
main(void)
{
  static char buf[100];
  int fd;

  // 确保控制台设备被打开，并且是文件描述符 0、1、2（标准输入、输出、错误）
  while((fd = open("console", O_RDWR)) >= 0){
    if(fd >= 3){
      close(fd);
      break;
    }
  }

  // 读取用户输入的命令行，并解析执行。
  while(getcmd(buf, sizeof(buf)) >= 0){ 
    char *cmd = buf; // cmd 指向用户输入的命令行字符串
    while (*cmd == ' ' || *cmd == '\t') cmd++; 
    // 跳过命令行开头的空格和制表符，直到找到第一个非空字符为止。
    if (*cmd == '\n') continue; 
    // 如果命令行只有空格或制表符或直接按下 Enter 键，那么 cmd 将指向一个换行符 '\n'
    // 此时继续下一次循环，等待用户输入新的命令行。
    if(cmd[0] == 'c' && cmd[1] == 'd' && cmd[2] == ' '){
      // 处理 cd 命令，改变当前工作目录
      // chdir 函数用于改变当前工作目录，参数 cmd+3 是指向 cd 命令后面路径字符串的指针
      cmd[strlen(cmd)-1] = 0;  // 去掉末尾的换行符
      if(chdir(cmd+3) < 0) fprintf(2, "cannot cd %s\n", cmd+3);
    } 
    else {
      if(fork1() == 0) runcmd(parsecmd(cmd)); 
      // parsecmd函数将cmd转换为一个cmd结构体，
      // runcmd函数执行这个cmd结构体表示的命令
      wait(0); // 父进程等待子进程执行完毕后继续下一次循环，等待用户输入新的命令行。
    }
  }
  exit(0);
}

void
panic(char *s)
{
  // 输出错误信息并终止程序
  fprintf(2, "%s\n", s);
  exit(1);
}

int
fork1(void)
{
  int pid;

  pid = fork();
  if(pid == -1) panic("fork");
  return pid;
}

//PAGEBREAK!
// Constructors 结构体初始化

struct cmd*
execcmd(void)
{
  struct execcmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = EXEC;
  return (struct cmd*)cmd;
}

struct cmd*
redircmd(struct cmd *subcmd, char *file, char *efile, int mode, int fd)
{
  struct redircmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = REDIR;
  cmd->cmd = subcmd;
  cmd->file = file;
  cmd->efile = efile;
  cmd->mode = mode;
  cmd->fd = fd;
  return (struct cmd*)cmd;
}

struct cmd*
pipecmd(struct cmd *left, struct cmd *right)
{
  struct pipecmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = PIPE;
  cmd->left = left;
  cmd->right = right;
  return (struct cmd*)cmd;
}

struct cmd*
listcmd(struct cmd *left, struct cmd *right)
{
  struct listcmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = LIST;
  cmd->left = left;
  cmd->right = right;
  return (struct cmd*)cmd;
}

struct cmd*
backcmd(struct cmd *subcmd)
{
  struct backcmd *cmd;

  cmd = malloc(sizeof(*cmd));
  memset(cmd, 0, sizeof(*cmd));
  cmd->type = BACK;
  cmd->cmd = subcmd;
  return (struct cmd*)cmd;
}
//PAGEBREAK!
// Parsing 分析输入，转化为cmd结构体

char whitespace[] = " \t\r\n\v";
char symbols[] = "<|>&;()";


int
gettoken(char **ps, char *es, char **q, char **eq)
{
  // gettoken函数将字符串拆成拆成token并返回 token 的类型
  // ps指向当前扫描位置
  // es指向输入字符串的结束位置
  // q和eq分别指向token的起始位置和结束位置
  char *s;
  int ret;

  s = *ps;
  while(s < es && strchr(whitespace, *s)) s++; // 跳过空白字符
  if(q) *q = s;
  ret = *s;
  switch(*s){
  case 0: break;
  case '|':
  case '(': 
  case ')':
  case ';':
  case '&':
  case '<': 
    s++; 
    break;
    // 如果当前字符是非'>'的特殊字符，则将 ret 设置为该字符，并将移动s，准备扫描下一个字符。
  case '>':
  // 如果当前字符是 '>'，则将 ret 设置为 '>'，并检查下一个字符是否也是 '>'
  // 如果是，则将 ret 设置为 '+'，表示追加重定向。
    s++;
    if(*s == '>'){
      ret = '+';
      s++;
    }
    break;
  default:
  // 如果当前字符既不是空白字符，也不是特殊字符，则将 ret 设置为 'a'，表示这是一个普通的 token。
    ret = 'a';
    while(s < es && !strchr(whitespace, *s) && !strchr(symbols, *s)) s++; 
    // 直接跳到下一个空白字符或特殊字符的位置，准备扫描下一个 token。
    break;
  }
  if(eq) *eq = s;
  while(s < es && strchr(whitespace, *s)) s++;
  *ps = s;
  return ret;
  // q和eq分别指向token的起始位置和结束位置，*ps被更新为下一个扫描位置，函数返回 token 的类型。
}

int
peek(char **ps, char *es, char *toks)
{
  // “偷偷向后看一个token”，不移动扫描位置
  char *s;
  s = *ps;
  while(s < es && strchr(whitespace, *s)) s++; 
  *ps = s; 
  return *s && strchr(toks, *s); 
  // 如果当前字符非空且在 toks 字符串中，则返回非零值，否则返回 0。
}

struct cmd *parseline(char**, char*);
struct cmd *parsepipe(char**, char*);
struct cmd *parseexec(char**, char*);
struct cmd *nulterminate(struct cmd*);

struct cmd*
parsecmd(char *s)
{
  char *es;
  struct cmd *cmd;

  es = s + strlen(s);
  cmd = parseline(&s, es);
  peek(&s, es, "");
  if(s != es){
    fprintf(2, "leftovers: %s\n", s);
    panic("syntax");
  }
  nulterminate(cmd);
  return cmd;
}

struct cmd*
parseline(char **ps, char *es)
{
  struct cmd *cmd;

  cmd = parsepipe(ps, es);
  // 优先级最低的是顺序执行和后台执行，先调用 parsepipe 解析优先级更高的管道命令
  while(peek(ps, es, "&")){
    // 后台执行
    gettoken(ps, es, 0, 0);
    cmd = backcmd(cmd);
  }
  if(peek(ps, es, ";")){
    // 顺序执行
    gettoken(ps, es, 0, 0);
    cmd = listcmd(cmd, parseline(ps, es));
  }
  return cmd;
}

struct cmd*
parsepipe(char **ps, char *es)
{
  struct cmd *cmd;
  cmd = parseexec(ps, es);
  // 先解析左侧的命令
  if(peek(ps, es, "|")) {
    // 若存在管道符，则继续解析右侧的命令
    // 递归调用 parsepipe 解析管道命令，构建一个 pipecmd 结构体，将左侧命令和右侧命令连接起来。
    gettoken(ps, es, 0, 0);
    cmd = pipecmd(cmd, parsepipe(ps, es)); 
  }
  return cmd;
}

struct cmd*
parseredirs(struct cmd *cmd, char **ps, char *es)
{
  int tok;
  char *q, *eq;

  while(peek(ps, es, "<>")){
    tok = gettoken(ps, es, 0, 0);
    if(gettoken(ps, es, &q, &eq) != 'a')
      panic("missing file for redirection");
    switch(tok){
    case '<':
      cmd = redircmd(cmd, q, eq, O_RDONLY, 0);
      break;
    case '>':
      cmd = redircmd(cmd, q, eq, O_WRONLY|O_CREATE|O_TRUNC, 1);
      break;
    case '+':  // >>
      cmd = redircmd(cmd, q, eq, O_WRONLY|O_CREATE, 1);
      break;
    }
  }
  return cmd;
}

struct cmd*
parseblock(char **ps, char *es)
{
  struct cmd *cmd;

  if(!peek(ps, es, "("))
    panic("parseblock");
  gettoken(ps, es, 0, 0);
  cmd = parseline(ps, es);
  if(!peek(ps, es, ")"))
    panic("syntax - missing )");
  gettoken(ps, es, 0, 0);
  cmd = parseredirs(cmd, ps, es);
  return cmd;
}

struct cmd*
parseexec(char **ps, char *es) // 解析一个基本命令
{
  char *q, *eq;
  int tok, argc;
  struct execcmd *cmd;
  struct cmd *ret;

  if(peek(ps, es, "(")) return parseblock(ps, es); 
  // 优先级最高的括号命令

  ret = execcmd();
  cmd = (struct execcmd*)ret;

  argc = 0;
  ret = parseredirs(ret, ps, es); // 解析重定向命令，处理完重定向后，继续解析普通命令和参数

  while(!peek(ps, es, "|)&;")){
    if((tok=gettoken(ps, es, &q, &eq)) == 0) break;
    if(tok != 'a') panic("syntax");
    cmd->argv[argc] = q;
    cmd->eargv[argc] = eq;
    argc++;
    if(argc >= MAXARGS) panic("too many args");
    ret = parseredirs(ret, ps, es);
  }
  cmd->argv[argc] = 0;
  cmd->eargv[argc] = 0;
  return ret;
}

// NUL-terminate all the counted strings.
struct cmd*
nulterminate(struct cmd *cmd)
{
  // 将 cmd 结构体中的所有字符串都以 '\0' 结尾，方便后续处理
  int i;
  struct backcmd *bcmd;
  struct execcmd *ecmd;
  struct listcmd *lcmd;
  struct pipecmd *pcmd;
  struct redircmd *rcmd;

  if(cmd == 0) return 0;

  switch(cmd->type){
  case EXEC:
    ecmd = (struct execcmd*)cmd;
    for(i=0; ecmd->argv[i]; i++)
      *ecmd->eargv[i] = 0;
    break;

  case REDIR:
    rcmd = (struct redircmd*)cmd;
    nulterminate(rcmd->cmd);
    *rcmd->efile = 0;
    break;

  case PIPE:
    pcmd = (struct pipecmd*)cmd;
    nulterminate(pcmd->left);
    nulterminate(pcmd->right);
    break;

  case LIST:
    lcmd = (struct listcmd*)cmd;
    nulterminate(lcmd->left);
    nulterminate(lcmd->right);
    break;

  case BACK:
    bcmd = (struct backcmd*)cmd;
    nulterminate(bcmd->cmd);
    break;
  }
  return cmd;
}
