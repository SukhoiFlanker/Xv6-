#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h" 

int match(char*, char*);
int matchhere(char*, char*);
int matchstar(int, char*, char*);


void find(char* path, char* target, char* cmd[]) 
{
    int fd;
    char* p;
    char buf[1024];
    struct dirent de;
    struct stat st;

    if ((fd = open(path, O_RDONLY)) < 0) {
        fprintf(2, "find: cannot open %s\n", path);
        return;
    }

    if (fstat(fd, &st) < 0) {
        fprintf(2, "find: cannot stat %s\n", path);
        close(fd);
        return;
    }

    if (st.type != T_DIR) {
        fprintf(2, "find: %s is not a directory\n", path);
        close(fd);
        return;
    }

    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof(buf)) {
        fprintf(2, "find: path too long\n");
        close(fd);
        return;
    }

    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';

    while (read(fd, &de, sizeof(de)) == sizeof(de)) {
        if (de.inum == 0) continue; // 跳过空文件夹
        memmove(p, de.name, DIRSIZ); // 将文件名复制到buf中路径的末尾
        p[DIRSIZ] = '\0'; // 将buf和p设置为普通字符串

        if (strcmp(p, ".") == 0 || strcmp(p, "..") == 0) continue; // 跳过当前目录和父目录

        if (stat(buf, &st) < 0) { // 获取文件状态信息
            fprintf(2, "find: cannot stat %s\n", buf);
            continue;
        }

        // 此时p指向当前文件的名字，buf指向当前文件的完整路径，均为普通字符串

        /* 一般匹配
        if (strcmp(p, target) == 0 && cmd == 0) fprintf(1, "%s\n", buf);
        else if (strcmp(p, target) == 0 && cmd != 0) {
            char* nargv[MAXARG];
            int i = 0;
            for (; cmd[i] != 0; i++) nargv[i] = cmd[i];
            nargv[i] = buf;
            nargv[i + 1] = 0;
            if (fork() == 0) {
                exec(nargv[0], nargv);
                fprintf(2, "find: exec %s failed\n", cmd[0]);
                exit(1);
            }
            wait(0); 
        }
        */

        // 正则表达式匹配
        int m = match(target, p);
        if (m && cmd == 0) fprintf(1, "%s\n", buf);
        else if (m && cmd != 0) {
            char* nargv[MAXARG];
            int i = 0;
            for (; cmd[i] != 0; i++) nargv[i] = cmd[i];
            nargv[i] = buf;
            nargv[i + 1] = 0;
            if (fork() == 0) {
                exec(nargv[0], nargv);
                fprintf(2, "find: exec %s failed\n", cmd[0]);
                exit(1);
            }
            wait(0); 
        }
        if (st.type == T_DIR) find(buf, target, cmd);
    }

    close(fd);

}

int main(int argc, char *argv[]) 
{
    if (argc < 3) {
        fprintf(2, "Usage: find <path> <target> ...\n");
        exit(1);
    }
    if (argc == 3) find(argv[1], argv[2], 0);
    else {
        if (strcmp(argv[3], "-exec") == 0 && argc > 4) {
            char* cmd[MAXARG];
            if (argc - 4 > MAXARG) {
                fprintf(2, "find: too many arguments for -exec\n");
                exit(1);
            }
            for (int i = 0; i < argc - 4; i++) cmd[i] = argv[i + 4];
            cmd[argc - 4] = 0;
            find(argv[1], argv[2], cmd);
        }
        else {
            fprintf(2, "Usage: find <path> <target> [-exec <command>]\n");
            exit(1);
        }
    }
    exit(0);
}

int match(char* pattern, char* text)
{
    if (pattern[0] == '^') return matchhere(pattern + 1, text);
    do {
        if (matchhere(pattern, text)) return 1;
    } while (*text++ != '\0');
    return 0;
}


int matchhere(char* pattern, char* text)
{
    if (pattern[0] == '\0') return 1;
    if (pattern[1] == '*') return matchstar(pattern[0], pattern + 2, text);
    if (pattern[0] == '$' && pattern[1] == '\0') return *text == '\0';
    if (*text != '\0' && (pattern[0] == '.' || pattern[0] == *text)) return matchhere(pattern + 1, text + 1);
    return 0; 
}


int matchstar(int c, char* pattern, char* text)
{
    do {
        if (matchhere(pattern, text)) return 1;
    } while (*text != '\0' && (*text++ == c || c == '.'));
    return 0;
}