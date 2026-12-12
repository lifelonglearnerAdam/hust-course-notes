# 数字逻辑

- `solve_kmap.py`：输入 2 至 4 个变量的最小项和无关项，查看格雷码排列、最简与或式与每个分组覆盖的格子。
- `gen_kmaps.py`：相关图示生成。
- [交通灯仿真](traffic-light/)：Logisim 电路、键盘演示面板和读取灯脚与数码管信号的 Java 检查程序。
- [电路图与绘图脚本](diagrams/)：BCD 加法器、Mealy 状态机、二位乘法器和可变分频器。
- 四位无符号比较器：[布尔表达式](comparator/expressions.txt)和[全部 256 对输入的真值表](comparator/truth-table.tsv)。从最高位往下看，第一对不相等的位就能决定大小。

先看脚本底部的示例输入。这里没有带上第三方芯片库、Logisim 安装包或教师题目原图。

```bash
python3 solve_kmap.py
python3 solve_kmap.py --bits 3 --ones 1 3 7 --dc 5
```

第二条命令中，5 号格是无关项，可以与 1、3、7 合成一组。输出 `--1` 表示 A、B 均可变化，只保留 C。删去 `--dc 5` 再比较结果。算法先最小化乘积项数，再最小化文字数。

绘图脚本需要的依赖以源码里的导入为准。
