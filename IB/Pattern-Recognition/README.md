# 模式识别

`dry_bean_classification.py` 是干豆分类实验脚本，包含数据检查、预处理、KNN、随机森林、SVM 与结果比较。

原始数据集：UCI Dry Bean Dataset，Koklu & Ozkan (2020)。

https://archive.ics.uci.edu/dataset/602/dry+bean+dataset

数据未随代码上传。按照脚本期待的格式，将 CSV 放在脚本旁边并命名为 `Dry_Bean_Dataset.csv` 后运行：

```bash
python3 -m venv .venv
# 激活虚拟环境后
pip install numpy pandas matplotlib seaborn scikit-learn
python dry_bean_classification.py
```

图会输出到 `figures/`。完整网格搜索可能比较慢，仓库的基础检查只检查语法，不把运行时间或历史分数写成新的实验结果。源码头部的学号和班级已从公开副本去掉。
