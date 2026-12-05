# SAT 求解器与星形数独

C99 课程设计，包含基本 DPLL、CDCL 扩展、CNF 解析和星形数独约束编码。如果想从棋盘看懂求解器，先跟着[编码手算](encoding.md)数一遍子句。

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
- [`benchmarks/check_star.py`](benchmarks/check_star.py)：不用 SAT 求解器，独立检查星形数独。传入按行排列的 81 个字符，空格用 `.` 表示，其余填 1～9；输出无解、唯一解或至少两解。
- [`benchmarks/verify_xor_certificate.py`](benchmarks/verify_xor_certificate.py)：给定 DIMACS CNF 和 JSON 证书，核对原文件哈希、子句编号和异或方程，检查能否组合出 `0=1`。一个两变量的完整例子和一份应当拒绝的不完整证书见 [`tests/course_resources.py`](../../tests/course_resources.py) 的 `certificate_checks`。
- 其余模块是搜索过程中的辅助逻辑。

教师原始算例、第三方题库、提交报告、个人标识与历史实验原包未上传。根目录的 `tests/smoke.py` 会生成两个很小的自测 CNF，检查 SAT / UNSAT，不将这些小测试说成课程正式 benchmark。
