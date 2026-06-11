#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

// 全局变量：比较操作计数器
long long compare_count = 0;
// 全局变量：记录合并排序和快速排序的子问题规模
int subproblem_sizes[2000000];
int subproblem_count = 0;

// 生成n个随机数（范围0~99999）
void generate_random_array(int *arr, int n) {
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 100000;
    }
}

// 复制数组
void copy_array(int *dest, int *src, int n) {
    for (int i = 0; i < n; i++) {
        dest[i] = src[i];
    }
}

// 冒泡排序
void bubble_sort(int *arr, int n) {
    compare_count = 0;
    for (int i = 0; i < n - 1; i++) {
        int swapped = 0;
        for (int j = 0; j < n - i - 1; j++) {
            compare_count++;
            if (arr[j] > arr[j + 1]) {
                int temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
                swapped = 1;
            }
        }
        if (!swapped) break; // 提前退出优化
    }
}

// 合并排序-合并过程
void merge(int *arr, int left, int mid, int right) {
    int n1 = mid - left + 1;
    int n2 = right - mid;
    
    int *L = (int *)malloc(n1 * sizeof(int));
    int *R = (int *)malloc(n2 * sizeof(int));
    
    for (int i = 0; i < n1; i++) L[i] = arr[left + i];
    for (int i = 0; i < n2; i++) R[i] = arr[mid + 1 + i];
    
    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        compare_count++;
        if (L[i] <= R[j]) {
            arr[k++] = L[i++];
        } else {
            arr[k++] = R[j++];
        }
    }
    
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
    
    free(L);
    free(R);
}

// 合并排序-递归过程
void merge_sort(int *arr, int left, int right) {
    // 记录子问题规模
    subproblem_sizes[subproblem_count++] = right - left + 1;
    
    if (left < right) {
        int mid = left + (right - left) / 2;
        merge_sort(arr, left, mid);
        merge_sort(arr, mid + 1, right);
        merge(arr, left, mid, right);
    }
}

// 快速排序-划分过程（三数取中优化，避免最坏情况）
int partition(int *arr, int low, int high) {
    // 三数取中选择基准，优化有序数组性能
    int mid = low + (high - low) / 2;
    if (arr[mid] > arr[high]) {
        int temp = arr[mid];
        arr[mid] = arr[high];
        arr[high] = temp;
    }
    if (arr[low] > arr[high]) {
        int temp = arr[low];
        arr[low] = arr[high];
        arr[high] = temp;
    }
    if (arr[mid] > arr[low]) {
        int temp = arr[mid];
        arr[mid] = arr[low];
        arr[low] = temp;
    }
    int pivot = arr[low];
    
    int i = low;
    int j = high;
    while (i < j) {
        // 从右往左找小于基准的数
        while (i < j && arr[j] >= pivot) {
            compare_count++;
            j--;
        }
        arr[i] = arr[j];
        // 从左往右找大于基准的数
        while (i < j && arr[i] <= pivot) {
            compare_count++;
            i++;
        }
        arr[j] = arr[i];
    }
    arr[i] = pivot;
    return i;
}

// 快速排序-递归过程
void quick_sort(int *arr, int low, int high) {
    // 记录子问题规模
    subproblem_sizes[subproblem_count++] = high - low + 1;
    
    if (low < high) {
        int pi = partition(arr, low, high);
        quick_sort(arr, low, pi - 1);
        quick_sort(arr, pi + 1, high);
    }
}

// 保存所有规模的比较次数到统一CSV文件
void save_comparison_counts(int sizes[], long long bubble_counts[], 
                           long long merge_counts[], long long quick_counts[], 
                           int num_sizes, char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("无法打开文件 %s\n", filename);
        return;
    }
    
    // 写入UTF-8 BOM，解决Excel中文乱码
    fprintf(fp, "\xEF\xBB\xBF");
    fprintf(fp, "输入规模,冒泡排序比较次数,合并排序比较次数,快速排序比较次数\n");
    for (int i = 0; i < num_sizes; i++) {
        fprintf(fp, "%d,%lld,%lld,%lld\n", 
                sizes[i], bubble_counts[i], merge_counts[i], quick_counts[i]);
    }
    
    fclose(fp);
    printf("比较次数数据已保存到 %s\n", filename);
}

// 追加保存子问题规模到统一总表（合并所有输入规模）
void append_subproblem_sizes(int input_size, char *filename) {
    FILE *fp = fopen(filename, "a"); // 追加模式
    if (fp == NULL) {
        printf("无法打开文件 %s\n", filename);
        return;
    }
    
    for (int i = 0; i < subproblem_count; i++) {
        fprintf(fp, "%d,%d,%d\n", input_size, i + 1, subproblem_sizes[i]);
    }
    
    fclose(fp);
}

int main() {
    //整个程序只初始化一次随机数种子
    srand((unsigned int)time(NULL));
    
    // 测试规模
    int sizes[] = {10, 100, 1000, 2000, 5000, 10000, 100000};
    int num_sizes = sizeof(sizes) / sizeof(sizes[0]);
    
    // 存储所有规模的比较次数
    long long bubble_counts[num_sizes];
    long long merge_counts[num_sizes];
    long long quick_counts[num_sizes];
    
    printf("=== 排序算法性能测试 ===\n\n");
    
    FILE *fp;
    // 初始化合并排序子问题文件
    fp = fopen("merge_subproblems_all.csv", "w");
    if (fp != NULL) {
    fprintf(fp, "\xEF\xBB\xBF"); // UTF-8 BOM
    fprintf(fp, "输入规模,子问题编号,子问题规模\n");
    fclose(fp);
    }

    // 初始化快速排序子问题文件
    fp = fopen("quick_subproblems_all.csv", "w");
    if (fp != NULL) {
    fprintf(fp, "\xEF\xBB\xBF"); // UTF-8 BOM
    fprintf(fp, "输入规模,子问题编号,子问题规模\n");
    fclose(fp);
    }

    for (int i = 0; i < num_sizes; i++) {
        int n = sizes[i];
        int *arr = (int *)malloc(n * sizeof(int));
        int *arr_copy = (int *)malloc(n * sizeof(int));
        
        generate_random_array(arr, n);
        
        printf("输入规模: %d\n", n);
        
        // 冒泡排序测试
        copy_array(arr_copy, arr, n);
        bubble_sort(arr_copy, n);
        bubble_counts[i] = compare_count;
        printf("冒泡排序比较次数: %lld\n", bubble_counts[i]);
        
        // 合并排序测试
        copy_array(arr_copy, arr, n);
        compare_count = 0;
        subproblem_count = 0;
        merge_sort(arr_copy, 0, n - 1);
        merge_counts[i] = compare_count;
        printf("合并排序比较次数: %lld\n", merge_counts[i]);
        append_subproblem_sizes(n, "merge_subproblems_all.csv");
        
        // 快速排序测试
        copy_array(arr_copy, arr, n);
        compare_count = 0;
        subproblem_count = 0;
        quick_sort(arr_copy, 0, n - 1);
        quick_counts[i] = compare_count;
        printf("快速排序比较次数: %lld\n", quick_counts[i]);
        append_subproblem_sizes(n, "quick_subproblems_all.csv");
        
        printf("-------------------------\n");
        
        free(arr);
        free(arr_copy);
    }
    
    // 保存所有比较次数到统一文件
    save_comparison_counts(sizes, bubble_counts, merge_counts, quick_counts, 
                          num_sizes, "comparison_counts.csv");
    
    // 两次100个随机数测试（验证输入数据等价类）
    printf("\n=== 输入数据等价类测试（100个随机数） ===\n\n");
    
    int n = 100;
    int *arr1 = (int *)malloc(n * sizeof(int));
    int *arr2 = (int *)malloc(n * sizeof(int));
    int *arr_copy = (int *)malloc(n * sizeof(int));
    
    // 生成两组不同的随机数组（种子已初始化，无需再调用srand）
    generate_random_array(arr1, n);
    generate_random_array(arr2, n);
    
    // 第一组数据
    printf("第一组100个随机数:\n");
    copy_array(arr_copy, arr1, n);
    bubble_sort(arr_copy, n);
    printf("冒泡排序比较次数: %lld\n", compare_count);
    
    copy_array(arr_copy, arr1, n);
    compare_count = 0;
    merge_sort(arr_copy, 0, n - 1);
    printf("合并排序比较次数: %lld\n", compare_count);
    
    copy_array(arr_copy, arr1, n);
    compare_count = 0;
    quick_sort(arr_copy, 0, n - 1);
    printf("快速排序比较次数: %lld\n", compare_count);
    
    // 第二组数据（与第一组不同，比较次数会不同）
    printf("\n第二组100个随机数:\n");
    copy_array(arr_copy, arr2, n);
    bubble_sort(arr_copy, n);
    printf("冒泡排序比较次数: %lld\n", compare_count);
    
    copy_array(arr_copy, arr2, n);
    compare_count = 0;
    merge_sort(arr_copy, 0, n - 1);
    printf("合并排序比较次数: %lld\n", compare_count);
    
    copy_array(arr_copy, arr2, n);
    compare_count = 0;
    quick_sort(arr_copy, 0, n - 1);
    printf("快速排序比较次数: %lld\n", compare_count);
    
    free(arr1);
    free(arr2);
    free(arr_copy);
    
    printf("\nC程序运行完成！\n");
    printf("生成的文件：\n");
    printf("1. comparison_counts.csv - 所有规模的比较次数数据(用于生成图表)\n");
    printf("2. merge_subproblems_all.csv - 合并排序所有子问题规模总表\n");
    printf("3. quick_subproblems_all.csv - 快速排序所有子问题规模总表\n");
    
    return 0;
}