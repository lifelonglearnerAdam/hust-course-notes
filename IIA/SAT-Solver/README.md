# SAT 求解器与星形数独

C99 课程设计，包含基本 DPLL、CDCL 扩展、CNF 解析和星形数独约束编码。

```bash
make
make basic
./sat /path/to/example.cnf 1000
./sat-basic /path/to/example.cnf 1000
```

第二个参数是 CPU 限时，单位毫秒。程序区分 SAT、UNSAT 和 UNKNOWN，并在输入文件旁保存 `.res`。数独模式通过菜单读取外部题库；题库没有随本仓库发布。

- `cnfparser.*`：输入与公式结构。
- `solver.c`：扩展求解器。
- `benchmarks/solver_dpll_basic.c`：基本求解器对照。
- `sudoku.*`：约束编码与游戏逻辑。
- 其余模块是搜索过程中的辅助逻辑。

### 核对求解结果

在本目录运行 `make check`（需要 C99 编译器、Make 和 Python 3.8+）。测试会为两个求解器分别生成 264 个小公式，用真值表独立判断 SAT / UNSAT，并把每组返回的 SAT 赋值代回原公式逐子句检查。失败时会打印求解器名称和 DIMACS 输入。

其中 255 个公式取自两个变量上的单文字和二文字子句；另有 9 个不含单文字子句的三变量公式。输入与结果写在临时目录。这些用例检查正确性，不用于比较速度，也不代替课程正式评测。教师算例、第三方题库、提交报告和个人标识均未上传。
