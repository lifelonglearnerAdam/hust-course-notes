CC      = gcc
CFLAGS  = -Wall -Wextra -g -O2 -std=c99
SRCS    = main.c cnfparser.c solver.c sudoku.c phaseheuristic.c xorpreprocess.c linearpropagation.c
HEADERS = cnfparser.h solver.h sudoku.h phaseheuristic.h xorpreprocess.h linearpropagation.h
TARGET  = sat
 
# Windows 可执行程序（需安装 mingw-w64 交叉编译器）
WINCC   = x86_64-w64-mingw32-gcc

.PHONY: all basic check exe clean

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

basic: sat-basic

check: all basic
	python3 tests/check_models.py

sat-basic: main.c cnfparser.c sudoku.c benchmarks/solver_dpll_basic.c $(HEADERS)
	$(CC) $(CFLAGS) -I. -o $@ main.c cnfparser.c sudoku.c benchmarks/solver_dpll_basic.c

exe: $(SRCS)
	$(WINCC) $(CFLAGS) -o sat.exe $(SRCS)

clean:
	rm -f $(TARGET) sat-basic sat.exe
