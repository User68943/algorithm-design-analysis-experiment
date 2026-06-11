import pandas as pd
import matplotlib.pyplot as plt

# 设置中文显示
plt.rcParams['font.sans-serif'] = ['SimHei']
plt.rcParams['axes.unicode_minus'] = False

# 读取比较次数数据
df = pd.read_csv('comparison_counts.csv')

# 创建画布
plt.figure(figsize=(12, 8), dpi=150)

# 绘制三种算法的对比折线图
plt.plot(df['输入规模'], df['冒泡排序比较次数'], marker='o', label='冒泡排序 O(n^2)', linewidth=2)
plt.plot(df['输入规模'], df['合并排序比较次数'], marker='s', label='合并排序 O(nlogn)', linewidth=2)
plt.plot(df['输入规模'], df['快速排序比较次数'], marker='^', label='快速排序 O(nlogn)', linewidth=2)

# 设置图表属性
plt.title('三种排序算法比较次数随输入规模变化对比', fontsize=14, pad=20)
plt.xlabel('输入规模 n', fontsize=12)
plt.ylabel('比较操作执行次数', fontsize=12)
plt.legend(fontsize=10)
plt.grid(True, linestyle='--', alpha=0.7)
plt.xscale('log')  # 对数坐标，更清晰展示增长率差异
plt.yscale('log')

# 添加数据标签
for x, y1, y2, y3 in zip(df['输入规模'],
                         df['冒泡排序比较次数'],
                         df['合并排序比较次数'],
                         df['快速排序比较次数']):
    plt.text(x, y1*1.1, f'{y1}', ha='center', va='bottom', fontsize=8)
    plt.text(x, y2*0.8, f'{y2}', ha='center', va='bottom', fontsize=8)
    plt.text(x, y3*1.1, f'{y3}', ha='center', va='bottom', fontsize=8)

# 保存高清图片（300dpi，适合插入实验报告）
plt.savefig('sorting_comparison.png', dpi=300, bbox_inches='tight')
plt.show()

print("图表已保存为 sorting_comparison.png")