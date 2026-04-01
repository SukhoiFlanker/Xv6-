# xv6-labs-2025 学习记录

这是我用于学习和记录 xv6 实验过程的仓库。内容以 `xv6-labs-2025` 为基础，结合我自己的代码实现、调试过程和实验笔记整理而成。

这个仓库更偏向：

- xv6 实验练习记录
- util 实验的解题思路整理
- 系统调用、指针、目录遍历与进程控制的学习笔记
- 后续继续扩展更多 lab 的个人实验档案

## 仓库导航

- [LAB1_UTIL_NOTES.md](LAB1_UTIL_NOTES.md)：Lab 1 `util` 实验记录、思路与踩坑总结
- `user/`：用户态程序实现
- `kernel/`：xv6 内核代码
- [grade-lab-util](grade-lab-util)：util 实验评分脚本
- [README](README)：原始 xv6 README，保留用于实验环境参考

## 当前进度

目前已经完成并实践过的 util lab 相关内容包括：

- `sleep`
- `sixfive`
- `memdump`
- `find`
- `find -exec`

## 推荐阅读顺序

如果你也是第一次做这个实验，我建议按下面顺序看：

1. 先看 [LAB1_UTIL_NOTES.md](LAB1_UTIL_NOTES.md)
2. 再看 `user/` 目录里对应题目的实现
3. 遇到目录遍历问题时重点参考 [user/ls.c](user/ls.c)
4. 遇到评分相关问题时直接查看 [grade-lab-util](grade-lab-util)

## 运行方式

常用命令：

```sh
make qemu
make qemu-fs
make grade
```

说明：

- `make qemu`：重新构建并启动 xv6
- `make qemu-fs`：保留已有文件系统镜像启动
- `make grade`：运行实验评分脚本

## 适合谁参考

这个仓库适合：

- 正在做 xv6 util lab 的同学
- 想理解 `open/read/fstat`、递归遍历目录、`fork/exec/wait` 基本用法的人
- 想看一份偏学习记录风格而不是只放答案的实验仓库的人

## 文档说明

由于根目录 [README](README) 会影响部分实验测试输入，因此展示型说明单独放在这份 `README_GITHUB.md` 中，避免影响 `make grade`。

## 后续计划

后面准备继续补充：

- util lab 全通过后的最终记录
- 其他 lab 的实验过程与笔记
- 更系统的调试总结

