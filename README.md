# 课程代码与学习记录

我是曾子墨，华中科技大学计算机科学与技术本科在读。这里放课程练习和可以在本机重做的小实验。想先看一个不需要安装环境的例子，可以下载[堆排序动画](IB/Data-Structures/heap-sort.html)，逐步对照二叉树和数组。

- 博客：https://zengzimo.cn/
- GitHub：https://github.com/lifelonglearnerAdam

按自己的学期整理，不是完整的课程资料库，也不保证每一份旧练习都没有问题。教材、教师课件、原始任务书、考试材料和个人成绩不放进来。引用往届同学的公开笔记时，单独列出处和许可。

## 目录

| 学期 | 课程 | 目前放了什么 |
| --- | --- | --- |
| IA | [C 语言程序设计](IA/C-Programming/) | 一些早期小练习，C / C++ 单文件 |
| IA | [网页入门](IA/Web-Basics/) | 第一张 HTML 页面；另有独立的番茄钟仓库 |
| IB | [数据结构](IB/Data-Structures/) | 顺序表、链表、树、图和离线堆排序动画 |
| IB | [离散数学](IB/Discrete-Math/) | 图、计数、函数等练习 |
| IB | [模式识别](IB/Pattern-Recognition/) | 干豆数据分类脚本，比较 KNN / 随机森林 / SVM |
| IB | [认知实习：图像处理](IB/Image-Processing/) | 给自己的图像生成布料褶皱，不需要实习照片 |
| IIA | [C++ 语言练习](IIA/Cpp-Practice/) | 指针、引用、深拷贝与移动语义 |
| IIA | [人工智能导论](IIA/Intro-ML/) | 四个 Jupyter 笔记本，从读 CSV 到回归与分类 |
| IIA | [计算机系统基础](IIA/Computer-Systems/) | 位运算、存储、平均分与排序、链接实验 |
| IIA | [数字逻辑](IIA/Digital-Logic/) | 卡诺图、电路图、比较器真值表、交通灯仿真与键盘演示 |
| IIA | [算法设计与分析](IIA/Algorithms/) | 跳石头、棋盘覆盖和新汉诺塔，带小规模穷举检查 |
| IIA | [程序设计课设](IIA/SAT-Solver/) | C99 SAT 求解器、星形数独和异或证书检查 |
| 自练 | [LeetCode 3336](Practice/LeetCode/3336/) | 用两个 GCD 记录不相交子序列，含 C 命令行入口 |

复习计算机组成、信号、计网、操作系统或编译原理，可从[往届同学的 20 篇笔记](References/Hust-opensource-Xuejie/)开始。每篇都有离线副本和上游原文链接，许可只适用于该目录。数学、物理、数据库以及部分书籍的配套练习另列[课程和原作者入口](References/README.md)。

地球科学的互动作品[《缺页湾》](https://lifelonglearneradam.github.io/queyewan/)在[独立仓库](https://github.com/lifelonglearnerAdam/queyewan)展示，这里不重复收录课件和结课材料。

`IA / IB / IIA` 是我本地使用的学期目录。CS:APP 等自学内容不等于在外校正式修课；课程名称和具体要求以学校当年的安排为准。

## 怎么看、怎么运行

每个课程目录有一份简短 README。大部分 C / C++ 小练习是独立程序，不应把整个目录一次性链接成一个可执行文件。

```bash
# 例如：编译单个 C 文件
gcc -std=c11 IA/C-Programming/hello.c -o /tmp/hello

# 跑可以自检的系统练习
make -C IIA/Computer-Systems/01-Bits check
make -C IIA/Computer-Systems/02-Average check

# 构建 SAT 两个版本
make -C IIA/SAT-Solver
make -C IIA/SAT-Solver basic

# 基础构建、匿名化与小样例检查
python3 tests/smoke.py
```

目前这些检查不等于覆盖了所有算法，也不运行完整机器学习网格搜索。外部数据集从原始发布方获取；入门笔记本则用合成数据和六行虚构的样例。Python 依赖见各课程说明。

## 后面怎么记

- 一个小问题或一个能运行的阶段，就留一次提交。
- 在课程目录里写短一点的笔记：输入是什么，卡在哪里，最后怎么处理。
- 旧代码有错就改，但保留 Git 记录，不把所有内容每次压成一个新文件。
- 发到公开仓库前，先检查身份信息、路径、凭证和第三方资料。

首次整理只修改了编码、换行以及公开示例里的个人标识；相关固定长度字符串替换为同长度的演示编号，避免脱敏时引入越界。原始课程文件没有被改写。

## 来源和使用

这里是自己的课程实践记录，不是学校官方仓库。实验可能使用课程接口与框架，保留原有说明，不将上游框架说成个人原创。第三方教材、教师课件和题库不在本仓库重新发布。

请先自己做，再拿代码对照。不要直接交成自己的作业。现有说明见 [NOTICE.md](NOTICE.md)。
