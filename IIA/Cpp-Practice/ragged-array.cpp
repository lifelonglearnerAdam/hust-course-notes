#include <iostream>

void matrix(int size) {
  int** rows = new int*[size]();

  for (int row = 0; row < size; ++row) {
    int columns = size - row;
    rows[row] = new int[columns]();

    for (int col = 0; col < columns; ++col) {
      std::cout << rows[row][col] << ' ';
    }

    std::cout << '\n';
  }

  for (int row = 0; row < size; ++row) {
    delete[] rows[row];
  }
  delete[] rows;
}

int main() {
  matrix(7);
  return 0;
}
