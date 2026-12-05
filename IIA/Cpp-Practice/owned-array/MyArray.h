#pragma once

#include <string>

//作者：曾子墨
class MyArray {
private:
  int size = 0; //数组的元素个数
  int* p = nullptr; // 指向数组首元素。

public:
  explicit MyArray(int size = 10); // 创建对象时指定大小，默认是10。
  MyArray(const MyArray& old); // 深拷贝：为新对象分配独立数组，并复制元素。
  MyArray& operator=(const MyArray& rhs); // 深拷贝赋值：用右侧对象的数组内容更新当前对象。
  MyArray(MyArray&& old) noexcept; // 接管原对象的数组，并将原对象置空。
  MyArray& operator=(MyArray&& rhs) noexcept; // 移动赋值：接管右侧对象的数组，并将其置空。
  int length() const; // 返回数组的元素个数。
  int& get(int index); // 公开练习版先检查下标。
  std::string toString() const; // 返回用空格分隔各元素的字符串。
  ~MyArray(); // 对象销毁时，释放它拥有的动态数组。
  bool isEmpty() const; // size为0或p为空时，返回true。
  bool equals(const MyArray& other) const; // 两者都非空、长度相同且各元素相等时，返回true。
  const int* getP() const; // 仅供测试：返回内部数组指针。
};
