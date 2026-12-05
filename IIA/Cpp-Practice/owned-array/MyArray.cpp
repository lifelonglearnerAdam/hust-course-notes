#include "MyArray.h"
#include <stdexcept>

// 作者：曾子墨
// 申请数组空间，并将所有元素初始化为0。
MyArray::MyArray(int size)
  : size(size) {
  if (size < 0) throw std::invalid_argument("Negative array size");
  p = new int[size]{};
}
// 释放本对象拥有的动态数组。
MyArray::~MyArray() {
  delete[] p;
  p = nullptr;
  size = 0;
}
int MyArray::length() const {
  return size;
}

int& MyArray::get(int index) {
  if (index < 0 || index >= size) throw std::out_of_range("Array index out of range");
  return p[index];
}
bool MyArray::isEmpty() const {
  return size == 0 || p == nullptr;
}

// 仅供测试，返回内部数组的地址。
const int* MyArray::getP() const {
  return p;
}
std::string MyArray::toString() const {
  if(isEmpty()) {
    return "";
  }

  std::string result;
  for (int i = 0; i < size; ++i) {
    // 从第二个元素起，先添加空格，避免末尾多出空格。
    if (i > 0) {
      result += " ";
    }
    result += std::to_string(p[i]);
  }
  return result;
}
bool MyArray::equals(const MyArray& other) const {
  // 按题目要求：任意一方为空，或者长度不同，都不相等。
  if (isEmpty() || other.isEmpty() || size != other.size) {
    return false;
  }

  for (int i = 0; i < size; ++i) {
    if (p[i] != other.p[i]) {
      return false;
    }
  }
  return true;
}
// 深拷贝：为新对象分配独立数组，再复制元素。
MyArray::MyArray(const MyArray& old)
  : size(old.size), p(new int[old.size]) {
  for (int i = 0; i < size; ++i) {
    p[i] = old.p[i];
  }
}

MyArray& MyArray::operator=(const MyArray& rhs) {
  // 自赋值时保留原有数据。
  if (this == &rhs) {
    return *this;
  }

  // 先准备新数组，申请失败时原数组仍然保留。
  int* newP = new int[rhs.size];
  for (int i = 0; i < rhs.size; ++i) {
    newP[i] = rhs.p[i];
  }

  delete[] p;
  p = newP;
  size = rhs.size;
  return *this;
}
// 接管原对象的数组，并将原对象置空。
MyArray::MyArray(MyArray&& old) noexcept
  : size(old.size), p(old.p) {
  old.p = nullptr;
  old.size = 0;
}

MyArray& MyArray::operator=(MyArray&& rhs) noexcept {
  // 防止自己移动给自己时误删数组。
  if (this == &rhs) {
    return *this;
  }

  // 释放左侧对象原有的数组，再接管右侧对象的数组。
  delete[] p;
  p = rhs.p;
  size = rhs.size;

  rhs.p = nullptr;
  rhs.size = 0;
  return *this;
}
