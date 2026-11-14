# -*- coding: utf-8 -*-
"""
干豆品种分类 —— 基于KNN、随机森林、SVM的比较研究
作者：曾子墨
数据集来源：UCI Dry Bean Dataset (Koklu & Ozkan, 2020)
          https://archive.ics.uci.edu/dataset/602/dry+bean+dataset

本脚本实现了完整的机器学习流程：
  1. 数据加载与初步检查
  2. 探索性数据分析（EDA）及可视化
  3. 数据预处理与特征选择
  4. K-近邻（KNN）模型训练与评估
  5. 随机森林（Random Forest）模型训练与评估
  6. 支持向量机（SVM）模型训练与评估
  7. 三种模型的综合比较

输出所有图表到 figures/ 目录，评估指标打印到控制台。
"""

import os
import time
import warnings
import numpy as np
import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

from sklearn.model_selection import train_test_split, GridSearchCV
from sklearn.preprocessing import StandardScaler, LabelEncoder
from sklearn.neighbors import KNeighborsClassifier
from sklearn.ensemble import RandomForestClassifier
from sklearn.svm import SVC
from sklearn.metrics import (accuracy_score, precision_score, recall_score,
                             f1_score, classification_report,
                             confusion_matrix, ConfusionMatrixDisplay)

warnings.filterwarnings('ignore')

# ---------- 全局设置 ----------
# 设置matplotlib中文字体：Windows用SimHei，如果系统没有SimHei就降级为英文
try:
    plt.rcParams['font.sans-serif'] = ['SimHei', 'Microsoft YaHei', 'DejaVu Sans']
except Exception:
    pass
plt.rcParams['axes.unicode_minus'] = False  # 解决负号显示为方块的问题
sns.set_style('whitegrid')  # seaborn的白色网格风格，图表看起来干净一些

# 输出目录：所有图表保存在 figures/ 下
OUTPUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'figures')
os.makedirs(OUTPUT_DIR, exist_ok=True)

# 数据集路径（和脚本放在同一目录下）
DATASET_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                            'Dry_Bean_Dataset.csv')

# 全局随机种子，保证每次运行结果一致
RANDOM_STATE = 42


# ============================================================
# 1. 数据加载与初步检查
# ============================================================

def load_and_inspect_data(filepath):
    """
    加载CSV数据集，做基本的完整性检查。

    参数：
        filepath: str —— CSV文件路径

    返回：
        df: pandas DataFrame —— 加载的数据

    说明：
        主要是看看数据长什么样、有没有空值、每列的类型对不对。
        这个数据集理论上没有缺失值（Koklu & Ozkan论文里提到过），
        但为了避免意外还是检查一下。
    """
    print('=' * 60)
    print('【步骤1】数据加载与初步检查')
    print('=' * 60)

    # 读取CSV文件
    df = pd.read_csv(filepath, encoding='utf-8-sig')
    print(f'\n数据加载成功！')
    print(f'  样本总数：{df.shape[0]}')
    print(f'  特征数量：{df.shape[1] - 1}（不含类别列）')
    print(f'  类别数量：{df["Class"].nunique()}')

    # 列名一览
    print(f'\n特征列名（共{df.shape[1]-1}个）：')
    feature_cols = [c for c in df.columns if c != 'Class']
    for i, col in enumerate(feature_cols, 1):
        print(f'  {i:2d}. {col}')

    # 检查缺失值 —— 确认一下每个特征有没有NaN
    missing = df.isnull().sum()
    if missing.sum() == 0:
        print('\n缺失值检查：所有特征均无缺失值，数据质量很好。')
    else:
        print('\n⚠ 存在缺失值！以下是缺失情况：')
        print(missing[missing > 0])

    # 检查数据类型 —— 应该全是数值型
    print(f'\n数据类型概况：')
    print(df.dtypes.value_counts().to_string())

    # 查看各类别的样本数分布
    print(f'\n各类别样本数量：')
    class_counts = df['Class'].value_counts()
    for cls, cnt in class_counts.items():
        print(f'  {cls:<12s}: {cnt:5d} ({cnt/len(df)*100:5.1f}%)')

    print(f'\n类别不平衡程度：最多/最少 = {class_counts.max()}/{class_counts.min()} '
          f'= {class_counts.max()/class_counts.min():.1f}倍')
    print('\n【步骤1完成】\n')
    return df


# ============================================================
# 2. 探索性数据分析（EDA）
# ============================================================

def exploratory_data_analysis(df):
    """
    对数据集进行全方位的探索性分析，生成多张可视化图表。

    参数：
        df: pandas DataFrame —— 原始数据

    生成的图表：
        - 类别样本量分布柱状图
        - 特征按类别的箱线图（分两个子图，每个8个特征）
        - 特征间相关性热力图（16x16）
        - 代表性特征的pairplot散点图矩阵
        - 易混淆品种的特征对比图（重点分析）

    说明：
        这部分是报告的核心。我不只是画几张图上交，而是想通过图表去理解：
        哪些特征对不同豆子区分度大？哪些豆子之间容易搞混？
    """
    print('=' * 60)
    print('【步骤2】探索性数据分析（EDA）')
    print('=' * 60)

    feature_cols = [c for c in df.columns if c != 'Class']
    n_features = len(feature_cols)
    target = 'Class'

    # ---- 2.1 类别分布柱状图 ----
    print('\n[2.1] 绘制类别分布图...')
    fig, ax = plt.subplots(figsize=(10, 5))
    class_counts = df[target].value_counts()
    bars = ax.bar(class_counts.index, class_counts.values,
                  color=sns.color_palette('Set2', n_colors=7))

    # 在柱子上标注数量
    for bar, val in zip(bars, class_counts.values):
        ax.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 50,
                str(val), ha='center', fontsize=10)

    ax.set_title('图2-1：各类干豆样本数量分布', fontsize=14, fontweight='bold')
    ax.set_xlabel('品种')
    ax.set_ylabel('样本数量')
    plt.xticks(rotation=30)
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'class_distribution.png'), dpi=150)
    plt.close()
    print('   已保存：figures/class_distribution.png')

    # ---- 2.2 特征按类别的箱线图（分两张大图） ----
    print('\n[2.2] 绘制各特征按类别分组的箱线图...')

    # 第一组：前8个特征
    fig, axes = plt.subplots(4, 2, figsize=(14, 18))
    axes = axes.flatten()
    for i, col in enumerate(feature_cols[:8]):
        # 用不同的方式组织数据：把DataFrame转成适合boxplot的格式
        df_box = df[[col, target]].copy()
        # seaborn的boxplot直接按hue分组
        sns.boxplot(x=target, y=col, data=df_box, ax=axes[i],
                    palette='Set2', hue=target, legend=False)
        axes[i].set_title(f'{col}', fontsize=11)
        axes[i].tick_params(axis='x', rotation=30)
        axes[i].set_xlabel('')
    plt.suptitle('图2-2a：前8个特征按品种的箱线图分布', fontsize=14, fontweight='bold', y=1.01)
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'feature_boxplot_1.png'), dpi=150,
                bbox_inches='tight')
    plt.close()

    # 第二组：后8个特征
    fig, axes = plt.subplots(4, 2, figsize=(14, 18))
    axes = axes.flatten()
    for i, col in enumerate(feature_cols[8:]):
        sns.boxplot(x=target, y=col, data=df, ax=axes[i],
                    palette='Set2', hue=target, legend=False)
        axes[i].set_title(f'{col}', fontsize=11)
        axes[i].tick_params(axis='x', rotation=30)
        axes[i].set_xlabel('')
    # 如果不满8个，把多余的子图关掉
    for j in range(len(feature_cols[8:]), len(axes)):
        axes[j].set_visible(False)
    plt.suptitle('图2-2b：后8个特征按品种的箱线图分布', fontsize=14, fontweight='bold', y=1.01)
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'feature_boxplot_2.png'), dpi=150,
                bbox_inches='tight')
    plt.close()
    print('   已保存：figures/feature_boxplot_1.png, feature_boxplot_2.png')

    # ---- 2.3 相关性热力图 ----
    print('\n[2.3] 绘制特征间相关性热力图...')
    # 计算16个特征之间的Pearson相关系数矩阵
    corr_matrix = df[feature_cols].corr()

    fig, ax = plt.subplots(figsize=(14, 12))
    mask = np.triu(np.ones_like(corr_matrix, dtype=bool))  # 只显示下三角，避免重复
    sns.heatmap(corr_matrix, mask=mask, annot=True, fmt='.2f',
                cmap='RdBu_r', center=0, vmin=-1, vmax=1,
                square=True, linewidths=0.5, ax=ax,
                annot_kws={'size': 7})
    ax.set_title('图2-3：16个特征间的Pearson相关系数热力图',
                 fontsize=14, fontweight='bold', pad=15)
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'correlation_heatmap.png'), dpi=150)
    plt.close()
    print('   已保存：figures/correlation_heatmap.png')

    # ---- 2.4 代表性特征pairplot ----
    print('\n[2.4] 绘制代表性特征的散点图矩阵...')
    # 选取6个代表性特征（避免16个特征全画导致图太大看不清）
    # 选法：从原始论文和相关性热力图来看，Area、Perimeter、MajorAxisLength、
    #       Eccentricity、Compactness、ShapeFactor1 比较有代表性
    selected_features = ['Area', 'Perimeter', 'MajorAxisLength',
                         'Eccentricity', 'Compactness', 'ShapeFactor1']
    pairplot_data = df[selected_features + [target]].copy()

    # pairplot在大数据集上可能慢，如果数据量太多就采样
    if len(pairplot_data) > 3000:
        pairplot_data = pairplot_data.sample(n=3000, random_state=RANDOM_STATE)

    g = sns.pairplot(pairplot_data, hue=target, diag_kind='kde',
                     palette='Set2', plot_kws={'alpha': 0.5, 's': 8})
    g.fig.suptitle('图2-4：代表性特征散点图矩阵（采样3000条）',
                   fontsize=14, fontweight='bold', y=1.02)
    g.fig.savefig(os.path.join(OUTPUT_DIR, 'feature_pairplot.png'), dpi=150,
                  bbox_inches='tight')
    plt.close()
    print('   已保存：figures/feature_pairplot.png')

    # ---- 2.5 易混淆品种特征对比（差异化亮点） ----
    print('\n[2.5] 分析易混淆品种...')

    # 先找一找哪些品种可能最难分
    # 思路：看每个品种的特征均值，找最接近的品种对
    class_means = df.groupby(target)[feature_cols].mean()
    # 用欧氏距离计算品种之间的"相似度"
    from scipy.spatial.distance import pdist, squareform
    from scipy import stats

    distances = squareform(pdist(class_means.values, metric='euclidean'))
    class_names = class_means.index.tolist()
    # 找距离最近（最相似）的品种对
    min_dist = float('inf')
    best_pair = (0, 1)
    for i in range(len(class_names)):
        for j in range(i+1, len(class_names)):
            if distances[i, j] < min_dist:
                min_dist = distances[i, j]
                best_pair = (i, j)
    c1, c2 = class_names[best_pair[0]], class_names[best_pair[1]]
    print(f'   特征均值最接近的品种对：{c1} vs {c2}（欧氏距离={min_dist:.3f}）')

    # 画这两个易混淆品种在关键特征上的分布对比
    fig, axes = plt.subplots(2, 3, figsize=(14, 9))
    axes = axes.flatten()
    compare_features = ['Area', 'Perimeter', 'MajorAxisLength',
                        'Eccentricity', 'Compactness', 'ShapeFactor1']
    subset = df[df[target].isin([c1, c2])].copy()

    for idx, feat in enumerate(compare_features):
        # 用KDE密度曲线来看两个品种在同一个特征上的分布差异
        for bean in [c1, c2]:
            bean_data = subset[subset[target] == bean][feat]
            sns.kdeplot(bean_data, ax=axes[idx], label=bean, fill=True, alpha=0.3)
        axes[idx].set_title(f'{feat}', fontsize=11)
        axes[idx].set_xlabel('')
        axes[idx].legend(fontsize=8)

    plt.suptitle(f'图2-5：易混淆品种对比 —— {c1} vs {c2}',
                 fontsize=14, fontweight='bold')
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'confusing_pair_analysis.png'), dpi=150)
    plt.close()
    print(f'   已保存：figures/confusing_pair_analysis.png')

    print('\n【步骤2完成】\n')
    return class_means


# ============================================================
# 3. 数据预处理与特征选择
# ============================================================

def preprocess_data(df, test_size=0.2):
    """
    数据预处理：标签编码、训练集/测试集划分、标准化。

    参数：
        df: pandas DataFrame —— 原始数据
        test_size: float —— 测试集比例，默认0.2（即8:2划分）

    返回：
        X_train, X_test: 标准化后的特征矩阵
        y_train, y_test: 编码后的标签
        scaler: StandardScaler对象（备用）
        label_encoder: LabelEncoder对象（用于还原标签名）
        feature_names: 特征名列表
        class_names: 类别名列表
    """
    print('=' * 60)
    print('【步骤3】数据预处理与特征选择')
    print('=' * 60)

    feature_cols = [c for c in df.columns if c != 'Class']
    target = 'Class'

    # ---- 3.1 标签编码 ----
    # 把7个品种名（字符串）映射成0-6的数字，这样sklearn才能处理
    print('\n[3.1] 标签编码：')
    le = LabelEncoder()
    y_all = le.fit_transform(df[target])
    print(f'  编码映射：', end=' ')
    for i, cls in enumerate(le.classes_):
        print(f'{cls}→{i}', end='  ')
    print()

    # ---- 3.2 特征和标签分离 ----
    X_all = df[feature_cols].values

    # ---- 3.3 训练集/测试集划分 ----
    # 用stratify=y保证训练集和测试集中各类别比例与原数据一致
    print(f'\n[3.2] 数据集划分（训练集:测试集 = {1-test_size}:{test_size}）：')
    X_train_raw, X_test_raw, y_train, y_test = train_test_split(
        X_all, y_all, test_size=test_size, random_state=RANDOM_STATE,
        stratify=y_all  # 分层采样，保持各类别比例
    )
    print(f'  训练集样本数：{len(X_train_raw)}')
    print(f'  测试集样本数：{len(X_test_raw)}')

    # 验证一下划分后各类别比例是否均衡
    for i, cls_name in enumerate(le.classes_):
        train_cnt = (y_train == i).sum()
        test_cnt = (y_test == i).sum()
        print(f'    {cls_name:<12s}: 训练{train_cnt:5d}  测试{test_cnt:5d}')

    # ---- 3.4 标准化 ----
    # KNN和SVM对特征的尺度非常敏感（因为KNN算欧氏距离，SVM用内积），
    # 必须把所有特征缩放到相同量级。随机森林虽然不太需要标准化，
    # 但为了统一处理，这里对所有数据都做标准化。
    print(f'\n[3.3] 特征标准化（Z-score）：')
    scaler = StandardScaler()
    X_train = scaler.fit_transform(X_train_raw)  # 对训练集做fit+transform
    X_test = scaler.transform(X_test_raw)         # 对测试集只做transform（用训练集的均值和标准差）
    print(f'  训练集均值范围：[{X_train.mean(axis=0).min():.6f}, '
          f'{X_train.mean(axis=0).max():.6f}]（标准化后应接近0）')
    print(f'  训练集标准差范围：[{X_train.std(axis=0).min():.6f}, '
          f'{X_train.std(axis=0).max():.6f}]（标准化后应接近1）')

    # ---- 3.5 特征重要性分析（基于随机森林） ----
    print(f'\n[3.4] 特征重要性分析（基于随机森林）：')
    # 先用一个初步的随机森林跑一遍，看看哪些特征贡献大
    rf_temp = RandomForestClassifier(n_estimators=100, random_state=RANDOM_STATE,
                                     n_jobs=-1)
    rf_temp.fit(X_train, y_train)

    # 获取特征重要性并排序
    feature_importances = rf_temp.feature_importances_
    importance_df = pd.DataFrame({
        '特征': feature_cols,
        '重要性': feature_importances
    }).sort_values('重要性', ascending=False)

    print(f'  特征重要性排名（Top 10）：')
    for _, row in importance_df.head(10).iterrows():
        bar = '█' * int(row['重要性'] / importance_df['重要性'].max() * 40)
        print(f'    {row["特征"]:<20s}: {row["重要性"]:.4f}  {bar}')

    # 画出特征重要性柱状图
    fig, ax = plt.subplots(figsize=(10, 6))
    top_features = importance_df.head(10)
    ax.barh(top_features['特征'][::-1], top_features['重要性'][::-1],
            color=sns.color_palette('Blues_d', n_colors=10))
    ax.set_xlabel('特征重要性（基于随机森林）')
    ax.set_title('图3-1：特征重要性排名（Top 10）', fontsize=14, fontweight='bold')
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'feature_importance.png'), dpi=150)
    plt.close()
    print('   已保存：figures/feature_importance.png')

    print('\n【步骤3完成】\n')
    return (X_train, X_test, y_train, y_test, scaler, le,
            feature_cols, le.classes_.tolist(), importance_df)


# ============================================================
# 4. KNN 模型
# ============================================================

def train_evaluate_knn(X_train, X_test, y_train, y_test, class_names):
    """
    训练并评估K-近邻（KNN）分类器。

    KNN的原理很简单：新样本来了，找离它最近的K个训练样本，
    哪一类占多数就判给哪一类。核心问题是K取多少合适。

    参数：
        X_train, X_test: 标准化后的特征
        y_train, y_test: 编码后的标签
        class_names: 类别名称列表

    返回：
        knn_model: 训练好的最优KNN模型
        knn_pred: 在测试集上的预测结果
        knn_metrics: 包含各项指标的字典
    """
    print('=' * 60)
    print('【步骤4】KNN模型训练与评估')
    print('=' * 60)

    # ---- 4.1 GridSearchCV搜索最优K值 ----
    # K的取值范围：1到30（太小容易过拟合，太大边界模糊）
    print('\n[4.1] 使用GridSearchCV搜索最优K值（1~30）...')
    param_grid = {'n_neighbors': list(range(1, 31))}
    knn_base = KNeighborsClassifier(weights='distance')
    # weights='distance' 表示距离越近的邻居权重越大，比简单的多数投票更合理

    grid_knn = GridSearchCV(knn_base, param_grid, cv=5,
                            scoring='accuracy', n_jobs=-1, verbose=0)
    start_time = time.time()
    grid_knn.fit(X_train, y_train)
    train_time = time.time() - start_time

    best_k = grid_knn.best_params_['n_neighbors']
    print(f'  最优K值：{best_k}')
    print(f'  最佳交叉验证准确率：{grid_knn.best_score_:.4f}')
    print(f'  训练耗时：{train_time:.1f}秒')

    # 画出K值选择的CV曲线
    k_values = range(1, 31)
    cv_scores = grid_knn.cv_results_['mean_test_score']
    fig, ax = plt.subplots(figsize=(8, 4))
    ax.plot(k_values, cv_scores, 'o-', color='steelblue', linewidth=1.5, markersize=4)
    ax.axvline(x=best_k, color='red', linestyle='--', alpha=0.7,
               label=f'最优K={best_k}')
    ax.set_xlabel('K值')
    ax.set_ylabel('交叉验证准确率')
    ax.set_title('图4-1：K值选择与交叉验证准确率', fontsize=14, fontweight='bold')
    ax.legend()
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'knn_k_selection.png'), dpi=150)
    plt.close()
    print('  已保存：figures/knn_k_selection.png')

    # ---- 4.2 用最优参数训练并预测 ----
    print(f'\n[4.2] 用K={best_k}训练最终模型并预测...')
    knn_model = grid_knn.best_estimator_
    pred_start = time.time()
    knn_pred = knn_model.predict(X_test)
    pred_time = time.time() - pred_start

    # ---- 4.3 评估 ----
    knn_acc = accuracy_score(y_test, knn_pred)
    knn_precision = precision_score(y_test, knn_pred, average='weighted', zero_division=0)
    knn_recall = recall_score(y_test, knn_pred, average='weighted', zero_division=0)
    knn_f1 = f1_score(y_test, knn_pred, average='weighted', zero_division=0)

    print(f'\n[4.3] KNN模型评估结果：')
    print(f'  准确率 (Accuracy):  {knn_acc:.4f}')
    print(f'  加权精确率 (Precision): {knn_precision:.4f}')
    print(f'  加权召回率 (Recall):    {knn_recall:.4f}')
    print(f'  加权F1分数 (F1-score):  {knn_f1:.4f}')
    print(f'  预测耗时：{pred_time:.3f}秒')
    print(f'\n详细分类报告：')
    print(classification_report(y_test, knn_pred, target_names=class_names,
                                zero_division=0))

    # 混淆矩阵
    cm_knn = confusion_matrix(y_test, knn_pred)
    fig, ax = plt.subplots(figsize=(8, 7))
    disp = ConfusionMatrixDisplay(confusion_matrix=cm_knn,
                                  display_labels=class_names)
    disp.plot(cmap='Blues', ax=ax, values_format='d')
    ax.set_title('图4-2：KNN混淆矩阵', fontsize=14, fontweight='bold')
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'knn_confusion_matrix.png'), dpi=150)
    plt.close()
    print('  已保存：figures/knn_confusion_matrix.png')

    knn_metrics = {
        '模型': 'KNN',
        '准确率': knn_acc,
        '加权精确率': knn_precision,
        '加权召回率': knn_recall,
        '加权F1': knn_f1,
        '训练时间(秒)': train_time,
        '预测时间(秒)': pred_time,
        '最优参数': f'K={best_k}'
    }
    print('\n【步骤4完成】\n')
    return knn_model, knn_pred, knn_metrics


# ============================================================
# 5. 随机森林模型
# ============================================================

def train_evaluate_random_forest(X_train, X_test, y_train, y_test,
                                  class_names, feature_names):
    """
    训练并评估随机森林分类器。

    随机森林本质上是一群决策树在投票。每棵树只看部分样本和部分特征，
    最后把所有人的预测汇总起来，少数服从多数。因为引入了随机性，
    所以不容易过拟合，而且还能给出特征重要性。

    参数：
        X_train, X_test: 标准化后的特征
        y_train, y_test: 编码后的标签
        class_names: 类别名称列表
        feature_names: 特征名称列表

    返回：
        rf_model: 训练好的最优随机森林模型
        rf_pred: 在测试集上的预测结果
        rf_metrics: 包含各项指标的字典
    """
    print('=' * 60)
    print('【步骤5】随机森林模型训练与评估')
    print('=' * 60)

    # ---- 5.1 GridSearchCV搜索最优参数 ----
    # n_estimators：树的数量（越多越稳定，但训练也越慢）
    # max_depth：每棵树的最大深度（限制过拟合）
    # min_samples_split：内部节点最少样本数
    print('\n[5.1] 使用GridSearchCV搜索最优参数...')
    param_grid = {
        'n_estimators': [50, 100, 150],
        'max_depth': [10, 20, 30, None],
        'min_samples_split': [2, 5]
    }

    rf_base = RandomForestClassifier(random_state=RANDOM_STATE, n_jobs=-1)
    grid_rf = GridSearchCV(rf_base, param_grid, cv=5,
                           scoring='accuracy', n_jobs=-1, verbose=0)

    start_time = time.time()
    grid_rf.fit(X_train, y_train)
    train_time = time.time() - start_time

    best_params = grid_rf.best_params_
    print(f'  最优参数：{best_params}')
    print(f'  最佳交叉验证准确率：{grid_rf.best_score_:.4f}')
    print(f'  训练耗时：{train_time:.1f}秒')

    # ---- 5.2 用最优参数训练并预测 ----
    print(f'\n[5.2] 用最优参数训练最终模型并预测...')
    rf_model = grid_rf.best_estimator_
    pred_start = time.time()
    rf_pred = rf_model.predict(X_test)
    pred_time = time.time() - pred_start

    # ---- 5.3 评估 ----
    rf_acc = accuracy_score(y_test, rf_pred)
    rf_precision = precision_score(y_test, rf_pred, average='weighted', zero_division=0)
    rf_recall = recall_score(y_test, rf_pred, average='weighted', zero_division=0)
    rf_f1 = f1_score(y_test, rf_pred, average='weighted', zero_division=0)

    print(f'\n[5.3] 随机森林评估结果：')
    print(f'  准确率 (Accuracy):  {rf_acc:.4f}')
    print(f'  加权精确率 (Precision): {rf_precision:.4f}')
    print(f'  加权召回率 (Recall):    {rf_recall:.4f}')
    print(f'  加权F1分数 (F1-score):  {rf_f1:.4f}')
    print(f'  预测耗时：{pred_time:.3f}秒')
    print(f'\n详细分类报告：')
    print(classification_report(y_test, rf_pred, target_names=class_names,
                                zero_division=0))

    # 混淆矩阵
    cm_rf = confusion_matrix(y_test, rf_pred)
    fig, ax = plt.subplots(figsize=(8, 7))
    disp = ConfusionMatrixDisplay(confusion_matrix=cm_rf,
                                  display_labels=class_names)
    disp.plot(cmap='Greens', ax=ax, values_format='d')
    ax.set_title('图5-1：随机森林混淆矩阵', fontsize=14, fontweight='bold')
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'rf_confusion_matrix.png'), dpi=150)
    plt.close()
    print('  已保存：figures/rf_confusion_matrix.png')

    rf_metrics = {
        '模型': '随机森林',
        '准确率': rf_acc,
        '加权精确率': rf_precision,
        '加权召回率': rf_recall,
        '加权F1': rf_f1,
        '训练时间(秒)': train_time,
        '预测时间(秒)': pred_time,
        '最优参数': str(best_params)
    }
    print('\n【步骤5完成】\n')
    return rf_model, rf_pred, rf_metrics


# ============================================================
# 6. SVM 模型
# ============================================================

def train_evaluate_svm(X_train, X_test, y_train, y_test, class_names):
    """
    训练并评估支持向量机（SVM）分类器。

    SVM的核心想法是找一个"最优分界线"（超平面），让不同类的样本
    离这个分界线越远越好。对于线性不可分的数据，通过核函数（kernel）
    把数据映射到高维空间，在那边找一个线性分界。

    参数：
        X_train, X_test: 标准化后的特征
        y_train, y_test: 编码后的标签
        class_names: 类别名称列表

    返回：
        svm_model: 训练好的最优SVM模型
        svm_pred: 在测试集上的预测结果
        svm_metrics: 包含各项指标的字典
    """
    print('=' * 60)
    print('【步骤6】SVM模型训练与评估')
    print('=' * 60)

    # ---- 6.1 GridSearchCV搜索最优参数 ----
    # SVM参数比较多，而且训练在大数据集上比较慢。
    # 这里搜索范围设得适中一些，避免跑太久。
    print('\n[6.1] 使用GridSearchCV搜索最优参数...')
    print('  （SVM训练较慢，请耐心等待...）')

    param_grid = {
        'C': [0.1, 1, 10],            # 正则化参数：越小越平滑，越大越拟合训练数据
        'gamma': ['scale', 0.1, 0.01], # RBF核的宽度参数
        'kernel': ['rbf']              # RBF核（高斯核）是SVM最常用的核函数
    }
    # 注意：这里只试RBF核，因为线性核一般不如RBF，而poly核参数太多、
    # 训练更慢。如果RBF效果不好再考虑调整。

    svm_base = SVC(random_state=RANDOM_STATE, probability=False)
    grid_svm = GridSearchCV(svm_base, param_grid, cv=3,
                            scoring='accuracy', n_jobs=-1, verbose=0)

    start_time = time.time()
    grid_svm.fit(X_train, y_train)
    train_time = time.time() - start_time

    best_params = grid_svm.best_params_
    print(f'  最优参数：{best_params}')
    print(f'  最佳交叉验证准确率：{grid_svm.best_score_:.4f}')
    print(f'  训练耗时：{train_time:.1f}秒')

    # ---- 6.2 用最优参数训练并预测 ----
    print(f'\n[6.2] 用最优参数训练最终模型并预测...')
    svm_model = grid_svm.best_estimator_
    pred_start = time.time()
    svm_pred = svm_model.predict(X_test)
    pred_time = time.time() - pred_start

    # ---- 6.3 评估 ----
    svm_acc = accuracy_score(y_test, svm_pred)
    svm_precision = precision_score(y_test, svm_pred, average='weighted', zero_division=0)
    svm_recall = recall_score(y_test, svm_pred, average='weighted', zero_division=0)
    svm_f1 = f1_score(y_test, svm_pred, average='weighted', zero_division=0)

    print(f'\n[6.3] SVM评估结果：')
    print(f'  准确率 (Accuracy):  {svm_acc:.4f}')
    print(f'  加权精确率 (Precision): {svm_precision:.4f}')
    print(f'  加权召回率 (Recall):    {svm_recall:.4f}')
    print(f'  加权F1分数 (F1-score):  {svm_f1:.4f}')
    print(f'  预测耗时：{pred_time:.3f}秒')
    print(f'\n详细分类报告：')
    print(classification_report(y_test, svm_pred, target_names=class_names,
                                zero_division=0))

    # 混淆矩阵
    cm_svm = confusion_matrix(y_test, svm_pred)
    fig, ax = plt.subplots(figsize=(8, 7))
    disp = ConfusionMatrixDisplay(confusion_matrix=cm_svm,
                                  display_labels=class_names)
    disp.plot(cmap='Oranges', ax=ax, values_format='d')
    ax.set_title('图6-1：SVM混淆矩阵', fontsize=14, fontweight='bold')
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'svm_confusion_matrix.png'), dpi=150)
    plt.close()
    print('  已保存：figures/svm_confusion_matrix.png')

    svm_metrics = {
        '模型': 'SVM',
        '准确率': svm_acc,
        '加权精确率': svm_precision,
        '加权召回率': svm_recall,
        '加权F1': svm_f1,
        '训练时间(秒)': train_time,
        '预测时间(秒)': pred_time,
        '最优参数': str(best_params)
    }
    print('\n【步骤6完成】\n')
    return svm_model, svm_pred, svm_metrics


# ============================================================
# 7. 模型综合比较
# ============================================================

def compare_models(all_metrics, y_test, knn_pred, rf_pred, svm_pred,
                   class_names):
    """
    对三种模型进行多维度综合比较。

    不只看整体准确率，还要看：
    - 每个类别的F1分数对比（有些模型对"困难类别"可能表现更好）
    - 训练和预测速度
    - 模型自身的可解释性等

    参数：
        all_metrics: 三个模型的指标字典列表
        y_test: 测试集真实标签
        knn_pred, rf_pred, svm_pred: 三个模型的预测结果
        class_names: 类别名称列表
    """
    print('=' * 60)
    print('【步骤7】三种模型综合比较')
    print('=' * 60)

    # ---- 7.1 汇总对比表 ----
    print('\n[7.1] 关键指标汇总对比表：')
    df_compare = pd.DataFrame(all_metrics)
    print(df_compare[['模型', '准确率', '加权F1', '训练时间(秒)', '预测时间(秒)']]
          .to_string(index=False))

    # ---- 7.2 并排柱状图：整体准确率和F1 ----
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))

    # 准确率对比
    models = [m['模型'] for m in all_metrics]
    accs = [m['准确率'] for m in all_metrics]
    f1s = [m['加权F1'] for m in all_metrics]

    colors = ['#5B9BD5', '#70AD47', '#ED7D31']  # 蓝、绿、橙
    ax1 = axes[0]
    bars1 = ax1.bar(models, accs, color=colors, width=0.5)
    ax1.set_ylim(min(accs)*0.95, max(accs)*1.02)
    ax1.set_ylabel('准确率 (Accuracy)')
    ax1.set_title('模型准确率对比', fontsize=13, fontweight='bold')
    for bar, val in zip(bars1, accs):
        ax1.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 0.002,
                 f'{val:.4f}', ha='center', fontsize=11, fontweight='bold')

    # F1分数对比
    ax2 = axes[1]
    bars2 = ax2.bar(models, f1s, color=colors, width=0.5)
    ax2.set_ylim(min(f1s)*0.95, max(f1s)*1.02)
    ax2.set_ylabel('加权F1分数')
    ax2.set_title('模型加权F1分数对比', fontsize=13, fontweight='bold')
    for bar, val in zip(bars2, f1s):
        ax2.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 0.002,
                 f'{val:.4f}', ha='center', fontsize=11, fontweight='bold')

    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'model_comparison_bar.png'), dpi=150)
    plt.close()
    print('  已保存：figures/model_comparison_bar.png')

    # ---- 7.3 各类别F1分数对比（关键分析） ----
    # 某些模型可能在整体上看起来差不多，但具体到某个"困难类别"差别就大了
    print('\n[7.2] 各类别F1分数详细对比：')

    # 计算每个模型在每个类别上的F1分数
    f1_per_class = {}
    for name, pred in [('KNN', knn_pred), ('RF', rf_pred), ('SVM', svm_pred)]:
        f1_per_class[name] = f1_score(y_test, pred, average=None)

    # 打印对比表
    print(f'  {"类别":<12s} {"KNN":>8s} {"随机森林":>8s} {"SVM":>8s}')
    print(f'  {"-"*12} {"-"*8} {"-"*8} {"-"*8}')
    for i, cls_name in enumerate(class_names):
        print(f'  {cls_name:<12s} {f1_per_class["KNN"][i]:8.4f} '
              f'{f1_per_class["RF"][i]:8.4f} {f1_per_class["SVM"][i]:8.4f}')

    # 画各类别F1的柱状图
    x = np.arange(len(class_names))
    width = 0.25
    fig, ax = plt.subplots(figsize=(12, 6))
    ax.bar(x - width, f1_per_class['KNN'], width, label='KNN',
           color='#5B9BD5')
    ax.bar(x, f1_per_class['RF'], width, label='随机森林',
           color='#70AD47')
    ax.bar(x + width, f1_per_class['SVM'], width, label='SVM',
           color='#ED7D31')
    ax.set_xlabel('品种')
    ax.set_ylabel('F1分数')
    ax.set_title('图7-2：三种模型在各类别上的F1分数对比',
                 fontsize=14, fontweight='bold')
    ax.set_xticks(x)
    ax.set_xticklabels(class_names, rotation=30)
    ax.legend()
    ax.set_ylim(0.7, 1.02)
    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'per_class_f1_comparison.png'), dpi=150)
    plt.close()
    print('  已保存：figures/per_class_f1_comparison.png')

    # ---- 7.4 训练/预测速度对比 ----
    print('\n[7.3] 训练与预测速度对比：')
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    train_times = [m['训练时间(秒)'] for m in all_metrics]
    pred_times = [m['预测时间(秒)'] for m in all_metrics]

    ax1 = axes[0]
    ax1.bar(models, train_times, color=colors, width=0.5)
    ax1.set_ylabel('训练时间（秒）')
    ax1.set_title('训练耗时对比', fontsize=13, fontweight='bold')
    for bar, val in zip(ax1.patches, train_times):
        ax1.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 0.1,
                 f'{val:.1f}s', ha='center', fontsize=10)

    ax2 = axes[1]
    ax2.bar(models, pred_times, color=colors, width=0.5)
    ax2.set_ylabel('预测时间（秒）')
    ax2.set_title('预测耗时对比', fontsize=13, fontweight='bold')
    for bar, val in zip(ax2.patches, pred_times):
        ax2.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 0.001,
                 f'{val:.3f}s', ha='center', fontsize=10)

    plt.tight_layout()
    fig.savefig(os.path.join(OUTPUT_DIR, 'training_prediction_time.png'), dpi=150)
    plt.close()
    print('  已保存：figures/training_prediction_time.png')

    print('\n【步骤7完成】\n')
    return df_compare


# ============================================================
# 8. 主函数
# ============================================================

def main():
    """
    主函数：按顺序执行完整的实验流程。

    流程：
      1. 加载数据
      2. EDA探索分析 + 生成可视化
      3. 数据预处理
      4. KNN模型训练与评估
      5. 随机森林训练与评估
      6. SVM训练与评估
      7. 三模型综合比较
      8. 输出最终结论
    """
    print('\n' + '█' * 60)
    print('  干豆品种分类实验 —— KNN / 随机森林 / SVM 比较研究')
    print('█' * 60 + '\n')

    total_start = time.time()

    # ---------- 步骤1：加载数据 ----------
    df = load_and_inspect_data(DATASET_PATH)

    # ---------- 步骤2：EDA ----------
    class_means = exploratory_data_analysis(df)

    # ---------- 步骤3：数据预处理 ----------
    (X_train, X_test, y_train, y_test,
     scaler, le, feature_names, class_names,
     importance_df) = preprocess_data(df)

    # ---------- 步骤4：KNN ----------
    knn_model, knn_pred, knn_metrics = train_evaluate_knn(
        X_train, X_test, y_train, y_test, class_names)

    # ---------- 步骤5：随机森林 ----------
    rf_model, rf_pred, rf_metrics = train_evaluate_random_forest(
        X_train, X_test, y_train, y_test, class_names, feature_names)

    # ---------- 步骤6：SVM ----------
    svm_model, svm_pred, svm_metrics = train_evaluate_svm(
        X_train, X_test, y_train, y_test, class_names)

    # ---------- 步骤7：模型比较 ----------
    all_metrics = [knn_metrics, rf_metrics, svm_metrics]
    df_compare = compare_models(all_metrics, y_test,
                                 knn_pred, rf_pred, svm_pred, class_names)

    # ---------- 最终总结 ----------
    total_time = time.time() - total_start
    print('=' * 60)
    print('【实验完成】')
    print('=' * 60)
    print(f'总耗时：{total_time:.1f}秒')
    print(f'\n各项指标汇总：')
    print(df_compare.to_string(index=False))
    print(f'\n所有图表已保存至：{OUTPUT_DIR}')
    print(f'\n最佳模型：{all_metrics[1]["模型"]} '
          f'(准确率={all_metrics[1]["准确率"]:.4f})')


if __name__ == '__main__':
    main()
