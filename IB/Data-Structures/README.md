# 数据结构

- `DataStructure.cpp`：顺序表。
- `linkedlist.cpp`：链表。
- `Tree.cpp`：树。
- `Graph.cpp`、`graph1.cpp`：图相关练习。
- 其余是排序、选择、图序列和路径等小程序。

想先看堆排序怎么换元素，可以下载 [`heap-sort.html`](heap-sort.html)，直接用浏览器打开。设定 3～31 个元素，点 **Next** 对照树和数组；绿色的是已排定的后缀。**Reset** 从同一组数重来，**Generate & Sort** 才会换一组数。

[`tools/inspect_docx.py`](tools/inspect_docx.py) 是另一个小工具：安装 `python-docx` 后，运行 `python3 tools/inspect_docx.py sample.docx`，它只在本机把文档段落和表格打印到终端。请提供自己的文档，输出可能包含原文中的个人信息。

每个有 `main` 的文件分别编译，不要一起链接。部分旧代码按当时课程与编译器环境编写，可能需要调整输入方式或平台相关部分。

```bash
g++ -std=c++17 linkedlist.cpp -o /tmp/linkedlist
```

没有带上提交报告、教师原始任务书、个人信息或重复的提交包。
