# 四个可重跑的 Python 笔记本

初学 pandas 可以先做前两份：两张图来自同一张表，`head(5)` 却少算了一行。后两份用固定随机种子生成数据，不需要下载数据集。

| 笔记本 | 可以核对的结果 |
| --- | --- |
| [读取 CSV](read-csv.ipynb) | 显示前五行；`info()` 显示全表有六行。 |
| [按数量画柱状图](room-counts.ipynb) | 三类记录的数量是 3、2、1。图片保存到 `build/room-counts.png`。 |
| [多项式回归](polynomial-regression.ipynb) | 在同一划分上比较 1～6 次曲线；这组数据上二次模型的测试 MSE 约为 1.43。 |
| [正则化与分类边界](regularization.ipynb) | 比较逻辑回归和 RBF SVM 的混淆矩阵。增大 `C` 时，边界改变不一定会改变测试集准确率。 |

在独立 Python 环境中进入本目录，运行：

```sh
python -m pip install jupyterlab numpy pandas matplotlib scikit-learn 'seaborn>=0.13'
python -m jupyterlab
```

打开一份 `.ipynb`，选择 Python 3，运行全部单元。仓库中笔记本的输出为空，图表会在运行时生成。[示例 CSV](rooms-demo.csv) 只有自行编造的编号和房型；不含课程数据、房东信息或真实地址。分类与回归笔记里的指标只对应各自的固定样本和划分。
