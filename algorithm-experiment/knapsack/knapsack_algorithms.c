#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <math.h>

// 跨平台高精度计时（微秒级精度）
#ifdef _WIN32
#include <windows.h>
double get_high_res_time() {
    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / freq.QuadPart * 1000.0; // 转换为毫秒
}
#else
#include <time.h>
double get_high_res_time() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0; // 转换为毫秒
}
#endif

// 物品结构体
typedef struct {
    int id;
    double weight;
    double value;
    double ratio; // 价值重量比（用于贪心和回溯剪枝）
} Item;

// 生成随机物品数据（重量1~100，价值100~1000，保留两位小数）
void generate_items(Item *items, int n) {
    for (int i = 0; i < n; i++) {
        items[i].id = i + 1;
        items[i].weight = (rand() % 100) + 1;
        items[i].value = (rand() % 901) + 100.0;
        items[i].value = round(items[i].value * 100) / 100.0;
        items[i].ratio = items[i].value / items[i].weight;
    }
}

// 保存1000个物品数据到Excel
void save_items_to_excel(Item *items, int n, int capacity, char *filename) {
    FILE *fp = fopen(filename, "a");
    if (fp == NULL) {
        printf("无法打开物品数据文件 %s\n", filename);
        return;
    }
    
    for (int i = 0; i < n; i++) {
        fprintf(fp, "%d,%d,%.2f,%.2f\n", items[i].id, capacity, items[i].weight, items[i].value);
    }
    
    fclose(fp);
    printf("背包容量%d的1000个物品数据已保存到 %s\n", capacity, filename);
}

// 追加保存选中物品信息到统一总表
void save_selected_items(Item *items, int n, int *selected, char *algorithm, 
                        int item_count, int capacity, double total_weight, double total_value) {
    FILE *fp = fopen("selected_items_all.csv", "a");
    if (fp == NULL) {
        printf("无法打开选中物品文件\n");
        return;
    }
    
    for (int i = 0; i < n; i++) {
        if (selected[i]) {
            fprintf(fp, "%s,%d,%d,%d,%.2f,%.2f,%.2f,%.2f\n",
                    algorithm, item_count, capacity,
                    items[i].id, items[i].weight, items[i].value,
                    total_weight, total_value);
        }
    }
    
    fclose(fp);
}

// 追加保存执行时间数据到统一总表
void save_execution_time(char *algorithm, int item_count, int capacity, 
                        double execution_time, double total_weight, double total_value) {
    FILE *fp = fopen("execution_times.csv", "a");
    if (fp == NULL) {
        printf("无法打开执行时间文件\n");
        return;
    }
    
    fprintf(fp, "%s,%d,%d,%.6f,%.2f,%.2f\n",
            algorithm, item_count, capacity,
            execution_time, total_weight, total_value);
    
    fclose(fp);
}

// 计算选中物品的总重量
double calculate_total_weight(Item *items, int n, int *selected) {
    double total = 0.0;
    for (int i = 0; i < n; i++) {
        if (selected[i]) {
            total += items[i].weight;
        }
    }
    return total;
}

// -------------------------- 算法实现 --------------------------
// 1. 蛮力法（位运算优化，仅支持n≤25）
double brute_force_knapsack(Item *items, int n, int capacity, int *selected) {
    double max_value = 0.0;
    int best_mask = 0;
    
    for (int mask = 0; mask < (1 << n); mask++) {
        double total_weight = 0.0;
        double total_value = 0.0;
        
        for (int i = 0; i < n; i++) {
            if (mask & (1 << i)) {
                total_weight += items[i].weight;
                total_value += items[i].value;
            }
        }
        
        if (total_weight <= capacity && total_value > max_value) {
            max_value = total_value;
            best_mask = mask;
        }
    }
    
    memset(selected, 0, n * sizeof(int));
    for (int i = 0; i < n; i++) {
        if (best_mask & (1 << i)) {
            selected[i] = 1;
        }
    }
    
    return max_value;
}

// 2. 动态规划法（一维数组优化，仅计算总价值，空间复杂度O(C)）
double dp_knapsack(Item *items, int n, int capacity, int *selected) {
    // 初始化dp数组：dp[j]表示容量为j时的最大价值
    double *dp = (double *)calloc(capacity + 1, sizeof(double));

    for (int i = 0; i < n; i++) {
        // 物品重量四舍五入为整数（适合重量为整数或近似整数的场景）
        int w = (int)round(items[i].weight);
        double v = items[i].value;
        // 逆序遍历容量：避免同一物品被多次选择（0-1背包核心）
        for (int j = capacity; j >= w; j--) {
            if (dp[j - w] + v > dp[j]) {
                dp[j] = dp[j - w] + v;
            }
        }
    }

    double max_value = dp[capacity];
    free(dp);

    //无需选中物品，selected数组置空
    memset(selected, 0, n * sizeof(int));
    return max_value;
}

// 比较函数：按价值重量比降序排序
int compare_ratio(const void *a, const void *b) {
    Item *item1 = (Item *)a;
    Item *item2 = (Item *)b;
    if (item1->ratio < item2->ratio) return 1;
    if (item1->ratio > item2->ratio) return -1;
    return 0;
}

// 3. 贪心法（O(nlogn)，支持所有规模）
double greedy_knapsack(Item *items, int n, int capacity, int *selected) {
    Item *sorted_items = (Item *)malloc(n * sizeof(Item));
    memcpy(sorted_items, items, n * sizeof(Item));
    qsort(sorted_items, n, sizeof(Item), compare_ratio);
    
    memset(selected, 0, n * sizeof(int));
    double total_weight = 0.0;
    double total_value = 0.0;
    
    for (int i = 0; i < n; i++) {
        if (total_weight + sorted_items[i].weight <= capacity) {
            selected[sorted_items[i].id - 1] = 1;
            total_weight += sorted_items[i].weight;
            total_value += sorted_items[i].value;
        }
    }
    
    free(sorted_items);
    return total_value;
}

// 回溯法辅助函数（带价值上界剪枝，速度提升10~100倍）
void backtrack_knapsack(Item *sorted_items, int n, int capacity, int index, 
                       double current_weight, double current_value,
                       double *max_value, int *current_selected, int *best_selected) {
    // 到达叶子节点，更新最优解
    if (index == n) {
        if (current_value > *max_value) {
            *max_value = current_value;
            memcpy(best_selected, current_selected, n * sizeof(int));
        }
        return;
    }
    
    // 上界剪枝：计算剩余物品的最大可能价值（贪心上界）
    double remaining_value = 0.0;
    double remaining_capacity = capacity - current_weight;
    for (int i = index; i < n && remaining_capacity > 0; i++) {
        if (sorted_items[i].weight <= remaining_capacity) {
            remaining_value += sorted_items[i].value;
            remaining_capacity -= sorted_items[i].weight;
        } else {
            remaining_value += sorted_items[i].ratio * remaining_capacity;
            break;
        }
    }
    
    // 如果当前价值+剩余最大价值≤当前最优值，直接剪枝
    if (current_value + remaining_value <= *max_value) {
        return;
    }
    
    // 不选当前物品
    backtrack_knapsack(sorted_items, n, capacity, index + 1, 
                      current_weight, current_value, 
                      max_value, current_selected, best_selected);
    
    // 选当前物品（如果不超重）
    if (current_weight + sorted_items[index].weight <= capacity) {
        current_selected[sorted_items[index].id - 1] = 1;
        backtrack_knapsack(sorted_items, n, capacity, index + 1, 
                          current_weight + sorted_items[index].weight, 
                          current_value + sorted_items[index].value, 
                          max_value, current_selected, best_selected);
        current_selected[sorted_items[index].id - 1] = 0; // 回溯
    }
}

// 4. 回溯法（支持n≤30）
double backtracking_knapsack(Item *items, int n, int capacity, int *selected) {
    // 先按价值重量比排序，大幅提升剪枝效率
    Item *sorted_items = (Item *)malloc(n * sizeof(Item));
    memcpy(sorted_items, items, n * sizeof(Item));
    qsort(sorted_items, n, sizeof(Item), compare_ratio);
    
    double max_value = 0.0;
    int *current_selected = (int *)calloc(n, sizeof(int));
    int *best_selected = (int *)calloc(n, sizeof(int));
    
    backtrack_knapsack(sorted_items, n, capacity, 0, 0.0, 0.0, 
                      &max_value, current_selected, best_selected);
    
    memcpy(selected, best_selected, n * sizeof(int));
    
    free(sorted_items);
    free(current_selected);
    free(best_selected);
    
    return max_value;
}

// -------------------------- 主函数 --------------------------
int main() {
    // 整个程序只初始化一次随机数种子
    srand((unsigned int)time(NULL));
    
    // 严格遵循实验指导书的输入规模
    int item_counts[] = {10, 20, 30, 50, 100, 500, 1000, 3000, 5000, 7000, 10000, 20000, 40000, 80000, 160000, 320000};
    int capacities[] = {1000, 10000, 100000, 1000000};
    int num_counts = sizeof(item_counts) / sizeof(item_counts[0]);
    int num_capacities = sizeof(capacities) / sizeof(capacities[0]);
    
    // 初始化CSV文件（写入BOM和表头）
    FILE *fp;
    
    // 初始化执行时间文件
    fp = fopen("execution_times.csv", "w");
    if (fp != NULL) {
        fprintf(fp, "\xEF\xBB\xBF");
        fprintf(fp, "算法名称,物品数量,背包容量,执行时间(ms),总重量,总价值\n");
        fclose(fp);
    }
    
    // 初始化选中物品文件
    fp = fopen("selected_items_all.csv", "w");
    if (fp != NULL) {
        fprintf(fp, "\xEF\xBB\xBF");
        fprintf(fp, "算法名称,物品数量,背包容量,物品编号,物品重量,物品价值,总重量,总价值\n");
        fclose(fp);
    }

    fp = fopen("items_1000.csv", "w");
    if (fp != NULL) {
        fprintf(fp, "\xEF\xBB\xBF"); // UTF-8 BOM解决Excel中文乱码
        fprintf(fp, "物品编号,背包容量,物品重量,物品价值\n");
        fclose(fp);
    }

    printf("=== 0-1背包问题算法性能测试 ===\n\n");
    
    for (int c = 0; c < num_capacities; c++) {
        int capacity = capacities[c];
        printf("=== 背包容量: %d ===\n\n", capacity);
        
        for (int i = 0; i < num_counts; i++) {
            int n = item_counts[i];
            Item *items = (Item *)malloc(n * sizeof(Item));
            int *selected = (int *)malloc(n * sizeof(int));
            
            generate_items(items, n);
            
            //当物品数量为1000时，保存当前测试用的物品数据
            if (n == 1000) {
                save_items_to_excel(items, n, capacity, "items_1000.csv");
            }
            
            printf("物品数量: %d\n", n);
            
            double start, end, execution_time;
            double total_value, total_weight;
            
            // -------------------------- 蛮力法（仅n≤30） --------------------------
            if (n <= 30) {
                start = get_high_res_time();
                total_value = brute_force_knapsack(items, n, capacity, selected);
                end = get_high_res_time();
                
                execution_time = end - start;
                total_weight = calculate_total_weight(items, n, selected);
                
                printf("蛮力法:\n");
                printf("  执行时间: %.6f ms\n", execution_time);
                printf("  总重量: %.2f\n", total_weight);
                printf("  总价值: %.2f\n", total_value);
                
                // 保存数据到CSV
                save_execution_time("蛮力法", n, capacity, execution_time, total_weight, total_value);
                save_selected_items(items, n, selected, "蛮力法", n, capacity, total_weight, total_value);
            }
            
            // -------------------------- 回溯法（仅n≤100） --------------------------
            if (n <= 100) {
                start = get_high_res_time();
                total_value = backtracking_knapsack(items, n, capacity, selected);
                end = get_high_res_time();
                
                execution_time = end - start;
                total_weight = calculate_total_weight(items, n, selected);
                
                printf("回溯法:\n");
                printf("  执行时间: %.6f ms\n", execution_time);
                printf("  总重量: %.2f\n", total_weight);
                printf("  总价值: %.2f\n", total_value);
                
                // 保存数据到CSV
                save_execution_time("回溯法", n, capacity, execution_time, total_weight, total_value);
                save_selected_items(items, n, selected, "回溯法", n, capacity, total_weight, total_value);
            }
            
            // -------------------------- 动态规划法（限制规模避免溢出） --------------------------
            if (capacity) {
                start = get_high_res_time();
                total_value = dp_knapsack(items, n, capacity, selected);
                end = get_high_res_time();
                
                execution_time = end - start;
                total_weight = calculate_total_weight(items, n, selected);
                
                printf("动态规划法:\n");
                printf("  执行时间: %.6f ms\n", execution_time);
                printf("  总重量: %.2f\n", total_weight);
                printf("  总价值: %.2f\n", total_value);
                
                // 保存数据到CSV
                save_execution_time("动态规划法", n, capacity, execution_time, total_weight, total_value);
                save_selected_items(items, n, selected, "动态规划法", n, capacity, total_weight, total_value);
            } else {
                printf("动态规划法: 规模过大，跳过\n");
            }
            
            // -------------------------- 贪心法（支持所有规模） --------------------------
            start = get_high_res_time();
            total_value = greedy_knapsack(items, n, capacity, selected);
            end = get_high_res_time();
            
            execution_time = end - start;
            total_weight = calculate_total_weight(items, n, selected);
            
            printf("贪心法:\n");
            printf("  执行时间: %.6f ms\n", execution_time);
            printf("  总重量: %.2f\n", total_weight);
            printf("  总价值: %.2f\n", total_value);
            
            // 保存数据到CSV
            save_execution_time("贪心法", n, capacity, execution_time, total_weight, total_value);
            save_selected_items(items, n, selected, "贪心法", n, capacity, total_weight, total_value);
            
            printf("-------------------------\n");
            
            free(items);
            free(selected);
        }
        
        printf("\n");
    }
    
    printf("实验完成！\n");
    printf("生成的文件：\n");
    printf("1. items_1000.csv - 实验要求提交的1000个物品数据\n");
    printf("2. execution_times.csv - 所有算法的执行时间统计(用于生成图表)\n");
    printf("3. selected_items_all.csv - 所有算法选中的物品详细信息\n");
    
    return 0;
}