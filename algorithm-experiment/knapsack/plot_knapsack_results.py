import pandas as pd
import matplotlib.pyplot as plt
import seaborn as sns

# 设置中文显示和图表风格
plt.rcParams['font.sans-serif'] = ['SimHei']
plt.rcParams['axes.unicode_minus'] = False
#sns.set_style("whitegrid")

# 读取执行时间数据
df = pd.read_csv('execution_times.csv')

# 按背包容量分组绘图
capacities = df['背包容量'].unique()

for cap in capacities:
    df_cap = df[df['背包容量'] == cap]

    # 创建画布
    plt.figure(figsize=(14, 8), dpi=150)

    # 绘制四种算法的执行时间对比
    sns.lineplot(data=df_cap, x='物品数量', y='执行时间(ms)',
                 hue='算法名称', marker='o', linewidth=2, markersize=6)

    # 设置图表属性
    plt.title(f'0-1背包算法执行时间对比（背包容量={cap}）', fontsize=14, pad=20)
    plt.xlabel('物品数量 n', fontsize=12)
    plt.ylabel('执行时间 (ms)', fontsize=12)
    plt.legend(title='算法', fontsize=10)
    plt.xscale('log')  # 对数坐标清晰展示不同算法的增长率差异
    plt.yscale('log')
    plt.grid(True, linestyle='--', alpha=0.7)

    # 保存高清图片
    plt.savefig(f'knapsack_time_comparison_cap_{cap}.png', dpi=300, bbox_inches='tight')
    plt.show()

# 生成所有容量的综合对比图（子图）
fig, axes = plt.subplots(1, 3, figsize=(18, 6), dpi=150)
for i, cap in enumerate(capacities):
    df_cap = df[df['背包容量'] == cap]
    sns.lineplot(data=df_cap, x='物品数量', y='执行时间(ms)',
                 hue='算法名称', marker='o', linewidth=2, ax=axes[i])
    axes[i].set_title(f'背包容量={cap}', fontsize=12)
    axes[i].set_xscale('log')
    axes[i].set_yscale('log')
    axes[i].set_xlabel('物品数量')
    axes[i].set_ylabel('执行时间 (ms)')
    axes[i].grid(True, linestyle='--', alpha=0.7)

plt.tight_layout()
plt.savefig('knapsack_time_comparison_all.png', dpi=300, bbox_inches='tight')
plt.show()

print("所有图表已保存完成！")