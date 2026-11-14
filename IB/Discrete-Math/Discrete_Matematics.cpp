// #include <iostream> 
// #include <stdio.h>
// using namespace std;

// int main() {
//     // 变量 n 用来存储集合 A 的大小
//     int n;
//     cin >> n;

//     // 数组 setA 用来存储集合 A 的元素
//     int setA[25];
//     for (int i = 0; i < n; i++) {
//         cin >> setA[i];
//     }

//     // 根据要求，首先输出空集
//     printf("emptyset\n");

//     /********** Begin **********/
//     // 在此区域编写核心代码
//     // 1. 按照字典序遍历所有可能的集合
//     // 2. 按照题目要求格式输出
//     //k表示当前子集的元素个数
//     for (int k = 1; k <= n; k++) {
//         int p[25]; // p数组用于记录当前组合中元素在setA中的下标
        
//         // 1. 初始化当前大小为 k 的第一个组合，即最小下标 0, 1, 2... k - 1
//         for (int i = 0; i < k; i++) {
//             p[i] = i; //- p[i] 存储的是 setA 的 下标 ，不是元素值,例如 p = {0, 2, 3} 表示选择 setA[0]、setA[2]、setA[3]，即元素 {1, 3, 4}
//         }
//         //内层while循环：遍历所有大小为k的组合
//         while (1) {
//             // 2. 按照题目要求格式输出当前组合
//             printf("{");
//             for (int i = 0; i < k; i++) {
//                 printf("%d", setA[p[i]]); //用下标取出元素值
//                 if (i < k - 1) {
//                     printf(",");
//                 }
//             }
//             printf("}\n");
            
//             // 3. 寻找下一个字典序的组合
//             // 条件 p[j] == n - k + j 表示这个位置已经到最大了
//             // 例如 n=4, k=2 时，p[1]=3 是最大（因为 n-k+1=3）
//             int j = k - 1;
//             while (j >= 0 && p[j] == n - k + j) {
//                 j--; //往左移动，找一个可以增大的位置
//             }
//             // 如果所有位置都到最大了，退出循环
//             if (j < 0) {
//                 break;
//             }
            
//             p[j]++;
//             // 后面的位置填入最小的可用下标， 保持字典序


//             for (int m = j + 1; m < k; m++) {
//                 p[m] = p[m - 1] + 1;
//             }
//         }
//     }

//     /********** End **********/

//     return 0;
// }



// int main1() {
//     // 变量 n 代表数值范围 1~n
//     // 变量 m 代表质数的个数
//     long long n;
//     int m;
//     scanf("%lld %d", &n, &m);

//     // 数组 primes 用来存储 m 个质数
//     int primes[15];
//     for (int i = 0; i < m; i++) {
//         scanf("%d", &primes[i]);
//     }
//     // 1. 遍历 m 个质数的所有非空子集
//     // 2. 对于每一个子集：
//     //    a. 计算子集中所有质数的乘积
//     //    b. 根据子集中元素的个数（奇数或偶数）
//     //    c. 对 n / 乘积 的结果进行加或减运算，累加到 result 中

//     // 变量 result 用于存储最终结果
//     long long result = 0;

//     for (int mask = 1; mask < (1 << m); ++mask) {
//         long long product = 1;
//         int count = 0;
//         for (int i = 0 ; i < m ; ++i) {
//             if (mask & (1 << i)) {
//                 product *= primes[i];
//                 count++;
//                 if (product > n) break;
//             }
//         }
//         if (product <= n) {
//             if (count % 2 == 1) {
//                 result += n / product;
//             }
//             else {
//                 result -= n / product;
//             }
//         }
//     }

//     // 输出最终结果
//     printf("%lld\n", result);

//     return 0;
// }

// int main2() {
//     // n: 表示集合 A = {0, 1, 2, ..., n}
//     int n;
//     scanf("%d", &n);

//     // m: 表示模数，用于定义同余关系
//     int m;
//     scanf("%d", &m);

//     /********** Begin **********/
//     // 在此区域编写核心代码
//     // 1. 外层循环遍历 m 个等价类，每个等价类由一个余数 i (从 0 到 m-1) 代表
//     // 2. 内层循环遍历集合 A 中的所有元素 j (从 0 到 n)
//     // 3. 在内层循环中，检查元素 j 是否属于由 i 代表的等价类，即 j % m == i
//     // 4. 如果是，则输出 j，并后面跟一个空格
//     // 5. 外层循环每执行完一次，就代表一个等价类的所有元素都已输出，此时需要换行
//     for (int i = 0 ; i < m ; ++i) {
//         int first = 1;
//         for (int j = 0 ; j <= n ; ++j) {
//             if (j % m == i) {
//                 if (first) first = 0;
//                 else printf(" ");
//                 printf("%d", j);
//             }
//         }
//         printf("\n");
//     }
    
    
    
    
//     /********** End **********/

//     return 0;
// }

// // 比较函数，用于 qsort 升序排序
// int comp(const void *a, const void *b) {
//     return (*(int*)a - *(int*)b);
// }

// int main3() {
//     // n: 集合 A 的大小
//     int n;
//     scanf("%d", &n);

//     // rel_mat: 存储 n x n 的偏序关系矩阵
//     int rel_mat[100][100];
//     for (int i = 0; i < n; i++) {
//         for (int j = 0; j < n; j++) {
//             scanf("%d", &rel_mat[i][j]);
//         }
//     }

//     // k: 子集 B 的大小
//     int k;
//     scanf("%d", &k);

//     // sub_b: 存储子集 B 的 k 个元素
//     int sub_b[100];
//     for (int i = 0; i < k; i++) {
//         scanf("%d", &sub_b[i]);
//     }
    
//     // 存储结果的数组
//     int great_e[100], least_e[100];
//     int max_e[100], min_e[100];
//     int g_cnt = 0, l_cnt = 0, max_cnt = 0, min_cnt = 0;


//     /********** Begin **********/
//     // 在此区域编写核心代码
//     // 提示: 矩阵 rel_mat[i][j] == 1 表示 (i + 1) <= (j + 1)
    
//     // 1. 找出极大元:
//     //    遍历子集 sub_b 中的每个元素 b。
//     //    对于每个 b, 再次遍历 sub_b 中所有元素 x。
//     //    如果找不到任何一个 x 使得 b < x (即 rel_mat[b - 1][x - 1] == 1 且 b != x),
//     //    那么 b就是一个极大元, 将其存入 max_e 数组。
//     for (int i = 0 ; i < k ; ++i) {
//         int b = sub_b[i];
//         int isMax = 1;
//         for (int j = 0 ; j < k ; ++j) {
//             int x = sub_b[j];
//             if ( b != x && rel_mat[b - 1][x - 1] == 1 && rel_mat[x - 1][b - 1] == 0) {
//                 isMax = 0;
//                 break;
//             }
//         }
//         if (isMax) max_e[max_cnt++] = b;
//     }
//     // 2. 找出极小元:
//     //    遍历子集 sub_b 中的每个元素 b。
//     //    对于每个 b, 再次遍历 sub_b 中所有元素 x。
//     //    如果找不到任何一个 x 使得 x < b (即 rel_mat[x - 1][b - 1] == 1 且 x != b),
//     //    那么 b 就是一个极小元, 将其存入 min_e 数组。
//     for (int i = 0 ; i < k ; ++i ) {
//         int b = sub_b[i];
//         int isMin = 1;
//         for (int j = 0 ; j < k ; ++j) {
//             int x = sub_b[j];
//             if (b != x && rel_mat[x - 1][b - 1] == 1 && rel_mat[b - 1][x - 1] == 0) {
//                 isMin = 0;
//                 break;
//             }
//         }
//         if (isMin) min_e[min_cnt++] = b;
//     }
    
//        // 3. 找出最大元
//     //    最大元一定是唯一的极大元。
//     //    如果极大元只有一个, 检查它是否大于等于 B 中所有元素。
//     //    如果都满足，则是最大元。
//     if (max_cnt == 1) {
//         int b = max_e[0];
//         int isGreat = 1;
//         for (int i = 0 ; i < k ; ++i) {
//             int x = sub_b[i];
//             if (b != x && rel_mat[x - 1][b - 1] == 0) {
//                 isGreat = 0;
//                 break;
//             }
//         }
//         if (isGreat) great_e[g_cnt++] = b;
//     }
//     // 4. 找出最小元:
//     //    最小元一定是唯一的极小元。
//     //    如果极小元只有一个, 检查它是否小于等于 B 中所有元素。
//     //    如果都满足，则是最小元。
//     if (min_cnt == 1) {
//         int b = min_e[0];
//         int isLeast = 1;
//         for (int i = 0 ; i < k ; ++i) {
//             int x = sub_b[i];
//             if (b != x &&rel_mat[b - 1][x - 1] == 0) {
//                 isLeast = 0;
//                 break;
//             }
//         }
//         if (isLeast) least_e[l_cnt++] = b;
//     }

//     // 5. 对四个结果数组分别进行升序排序。
//     //    qsort(great_e, g_cnt, sizeof(int), comp);
//     //    ... (以此类推)
//     qsort(great_e, g_cnt, sizeof(int), comp);
//     qsort(least_e, l_cnt, sizeof(int), comp);
//     qsort(max_e, max_cnt, sizeof(int), comp);
//     qsort(min_e, min_cnt, sizeof(int), comp);
    
    
    
//     /********** End **********/

//     // 输出最大元
//     for (int i = 0; i < g_cnt; i++) printf("%d%c", great_e[i], i == g_cnt - 1 ? '\n' : ' ');
//     if (g_cnt == 0) printf("\n");
    
//     // 输出最小元
//     for (int i = 0; i < l_cnt; i++) printf("%d%c", least_e[i], i == l_cnt - 1 ? '\n' : ' ');
//     if (l_cnt == 0) printf("\n");

//     // 输出极大元
//     for (int i = 0; i < max_cnt; i++) printf("%d%c", max_e[i], i == max_cnt - 1 ? '\n' : ' ');
//     if (max_cnt == 0) printf("\n");

//     // 输出极小元
//     for (int i = 0; i < min_cnt; i++) printf("%d%c", min_e[i], i == min_cnt - 1 ? '\n' : ' ');
//     if (min_cnt == 0) printf("\n");

//     return 0;
// }

// int main4() {
//     // 变量 n, m 分别表示集合 A, B 的大小
//     int n, m;
//     scanf("%d %d", &n, &m);

//     // 数组 setA 用于存储集合 A 的元素
//     int setA[100];
//     for (int i = 0; i < n; i++) {
//         scanf("%d", &setA[i]);
//     }

//     // 数组 setB 用于存储集合 B 的元素
//     int setB[100];
//     for (int i = 0; i < m; i++) {
//         scanf("%d", &setB[i]);
//     }

//     /********** Begin **********/
//     // 在此区域编写核心代码
//     // 1. 遍历集合 A 中的每一个元素。
//     // 2. 对于 A 中的每一个元素，再遍历集合 B 中的所有元素。
//     // 3. 按照 "A 中元素 B 中元素" 的格式输出序偶，每个序偶占一行。
//     for (int i = 0 ; i < n ; ++i) {
//         for (int j = 0 ; j < m ; ++j) {
//             printf("%d %d\n", setA[i], setB[j]);
//         }
//     }




//     /********** End **********/

//     return 0;
// }

// int main5() {
//     // n: 集合 A 的大小, m: 集合 B 的大小, k: 关系 R 中的序偶数量
//     int n, m, k;
//     scanf("%d %d %d", &n, &m, &k);

//     // relationMatrix: 存储 n x m 的关系矩阵 M_R
//     int relationMatrix[100][100];
    
//     // 默认情况下关系不存在，因此将矩阵所有元素初始化为 0
//     memset(relationMatrix, 0, sizeof(relationMatrix));

//     /********** Begin **********/
//     // 在此区域编写核心代码
//     // 1. 循环 k 次，读取所有的序偶
//     // 2. 对于读入的每一个序偶 <u, v>
//     // 3. 将 relationMatrix[u - 1][v - 1] 的值置为 1
//     //    (注意：题目输入的 u, v 是从 1 开始的，而数组下标是从 0 开始的)
//     for (int i = 0 ; i < k ; ++i) {
//         int u , v;
//         scanf("%d %d", &u, &v);
//         relationMatrix[u - 1][v - 1] = 1;
//     }




//     /********** End **********/

//     // 输出最终的 n x m 关系矩阵
//     for (int i = 0; i < n; i++) {
//         for (int j = 0; j < m; j++) {
//             printf("%d ", relationMatrix[i][j]);
//         }
//         printf("\n");
//     }

//     return 0;
// }

// int main6() {
//     // n: 集合 A 的大小, m: 幂次
//     int n, m;
//     scanf("%d %d", &n, &m);

//     // R: 存储 n x n 的关系矩阵
//     int R[50][50];
//     for (int i = 0; i < n; i++) {
//         for (int j = 0; j < n; j++) {
//             scanf("%d", &R[i][j]);
//         }
//     }

//     // result: 存储最终的 n x n 关系矩阵 R^m
//     int result[50][50];
//     // temp: 用于在矩阵乘法中存储中间结果
//     int temp[50][50];

//     /********** Begin **********/
//     // 在此区域编写核心代码
//     // 1. 考虑 m = 0 的情况
//     // 2. 进行矩阵乘法
//     if (m == 0) {
//         memset(result, 0 , sizeof(result));
//         for (int i = 0 ; i < n ; ++i) {
//             result[i][i] = 1;
//         }
//     }   else {
//         memcpy(result, R, sizeof(result));
//         for (int step = 1 ; step < m ; ++step) {
//             memcpy(temp, result, sizeof(result));
//             for (int i = 0 ; i < n ; ++i) {
//                 for (int j = 0 ; j < n ; ++j) {
//                     result[i][j] = 0;
//                     for (int k = 0 ; k < n ; ++k) {
//                         if (temp[i][k] == 1 && R[k][j] == 1) {
//                             result[i][j] = 1;
//                             break;
//                         }
//                     }
//                 }
//             }
//         }
//     }
    
    
//     /********** End **********/

//     // 输出最终的 n x n 结果矩阵
//     for (int i = 0; i < n; i++) {
//         for (int j = 0; j < n; j++) {
//             printf("%d ", result[i][j]);
//         }
//         printf("\n");
//     }

//     return 0;
// }

// int main7() {
//     // n: 集合 A 的大小
//     int n;
//     scanf("%d", &n);

//     // matrix: 存储 n x n 的关系矩阵
//     int matrix[100][100];
//     for (int i = 0; i < n; i++) {
//         for (int j = 0; j < n; j++) {
//             scanf("%d", &matrix[i][j]);
//         }
//     }

//     // isTransitive: 标记是否具有传递性，1 表示是，0 表示否。默认为是。
//     int isTransitive = 1;

//     /********** Begin **********/
//     // 在此区域编写核心代码
//     // 1. 使用三重循环遍历所有的 i, j, k 组合（i, j, k 从 0 到 n-1）
//     // 2. 在循环中，检查是否存在 matrix[i][j] == 1 且 matrix[j][k] == 1，但 matrix[i][k] == 0 的情况
//     // 3. 如果找到这样的三元组，说明关系不具有传递性。
//     // 4. 此时，应将 isTransitive 标志位置为 0，并可以提前跳出所有循环，因为已经找到了反例。
//     for (int i = 0 ; i < n && isTransitive ; ++i) {
//         for (int j = 0 ; j < n && isTransitive ; ++j) {
//             for (int k = 0 ; k < n && isTransitive ; ++k) {
//                 if (matrix[i][j] == 1 && matrix[j][k] == 1 && matrix[i][k] == 0) {
//                     isTransitive = 0;
//                     break;
//                 }
//             }
//         }
//     }
    
    
    
    
//     /********** End **********/

//     // 根据 isTransitive 标志位的值输出最终结果
//     if (isTransitive) {
//         printf("Transitivity\n");
//     } else {
//         printf("None\n");
//     }

//     return 0;
// }

// int main8() {
//     // n: 集合 A 的大小
//     int n;
//     scanf("%d", &n);

//     // matrix: 存储 n x n 的关系矩阵，将在此矩阵上直接计算传递闭包
//     int matrix[100][100];
//     for (int i = 0; i < n; i++) {
//         for (int j = 0; j < n; j++) {
//             scanf("%d", &matrix[i][j]);
//         }
//     }

//     /********** Begin **********/
//     // 在此区域使用 Warshall 算法实现传递闭包的计算
//     // 1. 使用三重循环，k 作为中间点，从 0 到 n - 1 遍历
//     // 2. 内层 i 和 j 循环，遍历矩阵的所有元素
//     // 3. 应用 Warshall 算法的核心思想：
//     //    如果存在从 i 到 k 的路径 (matrix[i][k] == 1) 
//     //    并且存在从 k 到 j 的路径 (matrix[k][j] == 1),
//     //    那么就一定存在从 i 到 j 的路径。
//     // 4. 更新 matrix[i][j] 的值: 
//     //    matrix[i][j] = matrix[i][j] || (matrix[i][k] && matrix[k][j]);
//     for (int k = 0 ; k < n ; ++k) {
//         for (int i = 0 ; i < n ; ++i) {
//             for (int j = 0 ; j < n ; ++j) {
//                 matrix[i][j] = matrix[i][j] || (matrix[i][k] && matrix[k][j]);
//             }
//         }
//     }
    
    
    
    
//     /********** End **********/

//     // 输出计算得到的 n x n 传递闭包矩阵
//     for (int i = 0; i < n; i++) {
//         for (int j = 0; j < n; j++) {
//             printf("%d ", matrix[i][j]);
//         }
//         printf("\n");
//     }

//     return 0;
// }

// int main9() {
//     // n: 集合 A = {1, 2, ..., n} 的大小
//     int n;
//     scanf("%d", &n);

//     // f_map: 存储置换函数 f。f_map[i-1] = j 表示 f(i) = j
//     int f_map[50];
//     for (int i = 0; i < n; i++) {
//         int u, v;
//         scanf("%d %d", &u, &v);
//         f_map[u - 1] = v;
//     }

//     // m: 复合的次数
//     int m;
//     scanf("%d", &m);

//     // res_map: 存储最终复合 m 次后的置换结果
//     int res_map[50];

//     // temp_map: 用于在循环中存储临时的计算结果
//     int temp_map[50];
    
//     // 初始化 res_map 为恒等置换, res_map[i-1] = i
//     for (int i = 0; i < n; i++) {
//         res_map[i] = i + 1;
//     }

//     /********** Begin **********/
//     // 在此区域编写核心代码
//     // 1. 循环 m 次。
//     // 2. 在每次循环中，计算一次复合：res_map = f o res_map
//     //    a. 遍历 A 中的所有元素 i (从 0 到 n-1，代表数字 1 到 n)
//     //    b. 当前 i + 1 经过 res_map 映射到 res_map[i]。
//     //    c. 再将 res_map[i] 作为 f_map 的输入，得到 f(res_map[i])。
//     //       由于 f_map 的下标是 0 - based，所以是 f_map[res_map[i] - 1]。
//     //    d. 将这个结果存入临时数组 temp_map[i]。
//     // 3. 一次复合计算完成后，将 temp_map 的内容复制回 res_map，为下一次复合做准备。
//     for (int step = 0 ; step < m ; ++step) {
//         for (int i = 0 ; i < n ; ++i) {
//             temp_map[i] = f_map[res_map[i] - 1];
//             res_map[i] = temp_map[i];
//         }
//     }
    
    
    
//     /********** End **********/

//     // 按格式输出最终 m 次置换后的结果
//     for (int i = 0; i < n; i++) {
//         printf("<%d,%d>\n", i + 1, res_map[i]);
//     }

//     return 0;
// }

