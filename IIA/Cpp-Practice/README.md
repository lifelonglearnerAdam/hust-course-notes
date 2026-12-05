# 用小程序看清 C++ 的引用和所有权

不想从定义背起，可以先跑 [`swap.cpp`](swap.cpp)。输出 `i=1, j=0`，因为两个引用操作的是调用者的变量。再把形参各自的 `&` 删掉，预测一次结果后重新编译。想在函数返回时看变量，可跟着[交换前后的 GDB 观察](swap-debug.md)走一遍。

```sh
g++ -std=c++17 -Wall -Wextra swap.cpp -o /tmp/swap-demo
/tmp/swap-demo
```

| 想观察什么 | 对照程序 |
| --- | --- |
| 输入反序的区间、指定个数求和 | [区间](interval.cpp)、[求和](sum.cpp) |
| 指针指向常量，还是指针本身不能改 | [const 与指针](const-pointers.cpp) |
| 用数组保存不同的函数 | [函数指针](function-pointers.cpp) |
| 改变量以后，引用读到原值还是新值 | [引用与临时对象](reference-lifetimes.cpp)、[返回元素引用](reference-return.cpp) |
| 数组作实参如何影响类型 | [四类形参](array-parameters.cpp)、[按 const 重载](const-overloads.cpp) |
| 各行长度不同的数组、静态对象的初值 | [三角数组](ragged-array.cpp)、[静态存储期](static-storage.cpp) |

[`owned-array/`](owned-array/) 是动态数组的拷贝和移动练习。复制后改一边，另一边应保持原样；移动后，目标接管原指针。公开版增加了下标检查，单独运行，不需要教学模板或 GoogleTest：

```sh
g++ -std=c++17 -Wall -Wextra owned-array/{MyArray,check}.cpp -o /tmp/array-check
/tmp/array-check
```

根目录里的 `.cpp` 各自有 `main`，请分别编译。这里不含原题、提交包或外校课程材料。
