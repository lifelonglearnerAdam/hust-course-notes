# 在交换前后看引用

从本目录编译 [`swap.cpp`](swap.cpp)。`-O0 -g` 方便按源码停下来观察；`&&` 确保编译失败时不会误调试旧程序。

```sh
g++ -std=c++17 -O0 -g swap.cpp -o /tmp/swap-demo && gdb -q /tmp/swap-demo
```

在 `(gdb)` 提示符下输入：

```gdb
break swap.cpp:4
run
print x
print y
finish
print i
print j
quit
```

在 `int temp = x` 执行之前，`x` 和 `y` 是 0 和 1。`finish` 执行到函数返回；此时看调用者的 `i` 和 `j`，它们应已变成 1 和 0。如果把两个引用形参改成值形参，重新编译后，调用者的两个数就不会交换。源码行号若有变化，把断点设在 `swap` 函数体的第一行。
