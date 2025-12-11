/**
 * LSC Solver based on Fast Local Search with "Best Solution" Tracking
 * Strategy: Maintain valid rows (permutations), minimize column conflicts via swaps.
 * Features: Time control, Argument parsing, Best solution tracking, Tabu mechanism.
 */

#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <random>
#include <chrono>
#include <iomanip>

using namespace std;

// --- 全局变量 ---
int N;
vector<vector<int>> grid;            // 当前搜索状态
vector<vector<int>> best_grid;       // 【新增】历史最优解
vector<vector<bool>> fixed_mask;     // 固定点标记
vector<vector<int>> col_counts;      // 辅助计数：col_counts[c][v]
long long total_conflicts = 0;       // 当前解的冲突分
long long best_conflicts = -1;       // 【新增】历史最优冲突分

// 随机数生成器
mt19937 rng;

// --- 计时器 ---
auto start_time = chrono::high_resolution_clock::now();
double time_limit = 10.0;

bool is_time_up() {
    auto curr = chrono::high_resolution_clock::now();
    double elapsed = chrono::duration<double>(curr - start_time).count();
    return elapsed > (time_limit - 0.2); // 预留 0.2 秒用于输出
}

// --- 核心逻辑 ---

// 初始化解：保证每一行都是 0..N-1 的排列，忽略列冲突
void initialize() {
    col_counts.assign(N, vector<int>(N, 0));
    
    for (int r = 0; r < N; ++r) {
        vector<bool> used(N, false);
        vector<int> free_cells;
        
        // 1. 标记固定点
        for (int c = 0; c < N; ++c) {
            if (fixed_mask[r][c]) {
                used[grid[r][c]] = true;
            } else {
                free_cells.push_back(c);
            }
        }
        
        // 2. 收集该行未使用的数字
        vector<int> available_nums;
        for (int v = 0; v < N; ++v) {
            if (!used[v]) available_nums.push_back(v);
        }
        
        // 3. 随机打乱并填入
        shuffle(available_nums.begin(), available_nums.end(), rng);
        for (size_t i = 0; i < free_cells.size(); ++i) {
            grid[r][free_cells[i]] = available_nums[i];
        }
    }

    // 4. 统计初始列冲突
    total_conflicts = 0;
    for (int c = 0; c < N; ++c) {
        for (int r = 0; r < N; ++r) {
            int val = grid[r][c];
            col_counts[c][val]++;
        }
    }
    // 计算冲突分 (Sum of counts > 1)
    for (int c = 0; c < N; ++c) {
        for (int v = 0; v < N; ++v) {
            if (col_counts[c][v] > 1) total_conflicts += (col_counts[c][v] - 1);
        }
    }

    // 【新增】初始化最优解存档
    best_conflicts = total_conflicts;
    best_grid = grid;
}

// 增量计算 Delta (优化版: O(1))
int calculate_delta(int r, int c1, int c2) {
    int v1 = grid[r][c1];
    int v2 = grid[r][c2];
    
    if (v1 == v2) return 0; 

    // 使用 "count-1" 作为代价函数，梯度更平滑
    int delta = 0;
    
    // c1 列变化 (移除 v1, 增加 v2)
    delta -= (col_counts[c1][v1] - 1); 
    delta += (col_counts[c1][v1] - 1 - 1 > 0 ? col_counts[c1][v1] - 2 : 0); 
    
    delta -= (col_counts[c1][v2] > 1 ? col_counts[c1][v2] - 1 : 0); 
    delta += (col_counts[c1][v2] + 1 > 1 ? col_counts[c1][v2] : 0); 

    // c2 列变化 (移除 v2, 增加 v1)
    delta -= (col_counts[c2][v2] - 1); 
    delta += (col_counts[c2][v2] - 1 - 1 > 0 ? col_counts[c2][v2] - 2 : 0); 

    delta -= (col_counts[c2][v1] > 1 ? col_counts[c2][v1] - 1 : 0); 
    delta += (col_counts[c2][v1] + 1 > 1 ? col_counts[c2][v1] : 0); 

    return delta;
}

// 执行交换并更新状态
void apply_move(int r, int c1, int c2) {
    int v1 = grid[r][c1];
    int v2 = grid[r][c2];

    col_counts[c1][v1]--;
    col_counts[c1][v2]++;
    col_counts[c2][v2]--;
    col_counts[c2][v1]++;

    swap(grid[r][c1], grid[r][c2]);
}

// ... (保留前面的头文件、全局变量、calculate_delta 等辅助函数) ...

// --- 必须保留 initialize() 函数，逻辑不变 ---

// 修改后的局部搜索：加入自动重启机制
void local_search() {
    long long iter = 0;
    long long no_improve_iter = 0; // 记录多少次迭代没有进步
    
    // 动态调整参数
    const int max_no_improve = 200000; // 如果 20万次没进步，就重启
    int tabu_tenure_base = N / 2;      // 禁忌长度基准

    vector<vector<long long>> tabu_list(N, vector<long long>(N, 0));

    // 外层循环：支持多次重启
    while (!is_time_up() && best_conflicts > 0) {
        
        iter++;
        no_improve_iter++;

        // --- 重启检查 (Restart Mechanism) ---
        // 如果卡住了，或者刚开始，执行一轮搜索
        if (no_improve_iter > max_no_improve) {
            // 只有当时间还充裕时才重启 (至少剩 10%)
            auto curr = chrono::high_resolution_clock::now();
            double elapsed = chrono::duration<double>(curr - start_time).count();
            if (elapsed < time_limit * 0.9) {
                // 执行重启：保留固定点，重新随机填充其他点
                initialize(); 
                // 重置当前搜索状态 grid 为新的随机状态 (注意: best_grid 不会被覆盖，除非新解更好)
                // 此时 total_conflicts 已经是新的初始值了
                
                // 重置计数器和禁忌表
                no_improve_iter = 0;
                fill(tabu_list.begin(), tabu_list.end(), vector<long long>(N, 0));
                
                // 可以在 stderr 输出一下重启信息用于观察 (提交时可注释)
                // cerr << "🔄 Stuck! Restarting at " << elapsed << "s..." << endl;
                continue; 
            }
        }

        // --- 以下是标准的局部搜索逻辑 (与之前类似) ---
        int r = iter % N; 
        
        vector<int> candidates;
        for (int c = 0; c < N; ++c) {
            if (!fixed_mask[r][c]) candidates.push_back(c);
        }

        if (candidates.size() < 2) continue;

        int best_delta = 1000000;
        int move_c1 = -1, move_c2 = -1;
        
        // 采样数可以稍微加大一点
        int samples = min((int)candidates.size() * 5, 100); 

        for (int k = 0; k < samples; ++k) {
            int idx1 = uniform_int_distribution<int>(0, candidates.size()-1)(rng);
            int idx2 = uniform_int_distribution<int>(0, candidates.size()-1)(rng);
            if (idx1 == idx2) continue;

            int c1 = candidates[idx1];
            int c2 = candidates[idx2];
            
            int delta = calculate_delta(r, c1, c2);
            bool is_tabu = (tabu_list[r][c1] > iter || tabu_list[r][c2] > iter);

            // 特赦准则：如果能打破历史最好记录，无视禁忌
            if (is_tabu && (total_conflicts + delta < best_conflicts)) {
                is_tabu = false; 
            }

            if (!is_tabu) {
                if (delta < best_delta) {
                    best_delta = delta;
                    move_c1 = c1;
                    move_c2 = c2;
                }
            }
        }

        if (move_c1 != -1) {
            // 接受准则：贪心 + 侧移
            if (best_delta <= 0) {
                apply_move(r, move_c1, move_c2);
                total_conflicts += best_delta;

                // 更新禁忌表 (加入一点随机性防止循环)
                int current_tenure = tabu_tenure_base + (iter % 10);
                tabu_list[r][move_c1] = iter + current_tenure;
                tabu_list[r][move_c2] = iter + current_tenure;

                // 更新全局最优
                if (total_conflicts < best_conflicts) {
                    best_conflicts = total_conflicts;
                    best_grid = grid;
                    no_improve_iter = 0; // 有进步，重置计数器
                }
            }
        }
    }
}

// ... (main 函数保持不变) ...

int main(int argc, char* argv[]) {
    // 0. I/O 加速
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    // 1. 参数解析与输入重定向
    time_limit = 10.0;
    int seed = 42;

    if (argc >= 2) time_limit = atof(argv[1]);
    if (argc >= 3) seed = atoi(argv[2]);
    rng.seed(seed);

    if (argc >= 4) {
        if (freopen(argv[3], "r", stdin) == NULL) {
            cerr << "❌ Error: Cannot open input file " << argv[3] << endl;
            return 1;
        }
    }

    // 2. 读取 N
    if (!(cin >> N)) return 0;

    // 3. 读取矩阵数据
    grid.assign(N, vector<int>(N, 0));
    fixed_mask.assign(N, vector<bool>(N, false));

    int r, c, val;
    while (cin >> r >> c >> val) {
        grid[r][c] = val;
        fixed_mask[r][c] = true;
    }

    // 4. 求解
    initialize();
    
    if (best_conflicts > 0) {
        local_search();
    }

    // 【重要】将当前 grid 恢复为历史最优 best_grid，用于输出和统计
    grid = best_grid;

    // 5. 输出解到 stdout
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            cout << grid[i][j] << (j == N - 1 ? "" : " ");
        }
        cout << "\n";
    }

    // 6. 最终统计 (基于 best_grid) 输出到 stderr
    int conflicting_rows = 0; // 行冲突 (理论上应为0)
    int conflicting_cols = 0; // 列冲突 (优化目标)

    // Check Rows
    for (int i = 0; i < N; ++i) {
        vector<int> cnt(N, 0);
        for (int j = 0; j < N; ++j) cnt[grid[i][j]]++;
        for (int k = 0; k < N; ++k) if (cnt[k] > 1) { conflicting_rows++; break; }
    }
    // Check Cols
    for (int j = 0; j < N; ++j) {
        vector<int> cnt(N, 0);
        for (int i = 0; i < N; ++i) cnt[grid[i][j]]++;
        for (int k = 0; k < N; ++k) if (cnt[k] > 1) { conflicting_cols++; break; }
    }

    cerr << "[Summary] N=" << N 
         << " | Final Best Obj: " << (conflicting_rows + conflicting_cols)
         << " (Rows:" << conflicting_rows << ", Cols:" << conflicting_cols << ")"
         << " | Time: " << fixed << setprecision(3) 
         << chrono::duration<double>(chrono::high_resolution_clock::now() - start_time).count() << "s" 
         << endl;

    return 0;
}