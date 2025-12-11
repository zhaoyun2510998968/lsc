#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>

using namespace std;

// 使用方法提示
void print_usage(const char* prog_name) {
    cerr << "用法: " << prog_name << " <题目输入文件路径> <解输出文件路径>" << endl;
    cerr << "示例: " << prog_name << " data/LSC/in/0.txt data/LSC/out/0.txt" << endl;
}

int main(int argc, char* argv[]) {
    // 1. 参数检查
    // if (argc < 3) {
    //     print_usage(argv[0]);
    //     return 1;
    // }

//    string problem_path = argv[1]; // 题目文件 (例如 data/LSC/in/8.txt)
//    string solution_path = argv[2]; // 解文件   (例如 data/LSC/out/8.txt)
    string problem_path = "data/LSC/in/8.txt";
    string solution_path = "data/LSC/out/8.txt";
    // 2. 读取题目文件 (获取 N 和 固定点)
    ifstream f_prob(problem_path);
    if (!f_prob.is_open()) {
        cerr << "❌ 错误: 无法打开题目文件: " << problem_path << endl;
        return 1;
    }

    int N;
    if (!(f_prob >> N)) {
        cerr << "❌ 错误: 题目文件格式错误 (无法读取 N)" << endl;
        return 1;
    }

    // 用于存储固定点约束：fixed_grid[r][c] = val (如果是 -1 表示该点未固定)
    vector<vector<int>> fixed_grid(N, vector<int>(N, -1));
    int r, c, val;
    int fixed_count = 0;
    while (f_prob >> r >> c >> val) {
        if (r >= 0 && r < N && c >= 0 && c < N) {
            fixed_grid[r][c] = val;
            fixed_count++;
        }
    }
    f_prob.close();

    cout << "✅ [题目读取成功] N=" << N << ", 固定点数量=" << fixed_count << endl;


    // 3. 读取解文件 (获取 N*N 矩阵)
    ifstream f_sol(solution_path);
    if (!f_sol.is_open()) {
        cerr << "❌ 错误: 无法打开解文件: " << solution_path << endl;
        return 1;
    }

    vector<vector<int>> grid(N, vector<int>(N));
    int read_count = 0;
    int temp_val;
    
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            if (f_sol >> temp_val) {
                grid[i][j] = temp_val;
                read_count++;
            } else {
                cerr << "❌ 错误: 解文件数据不足! 期望 " << N*N << " 个整数，实际只读到 " << read_count << " 个。" << endl;
                return 1;
            }
        }
    }
    f_sol.close();
    cout << "✅ [解文件读取成功]" << endl;


    // 4. 执行验证
    cout << "\n📊 开始验证..." << endl;
    cout << "----------------------------------" << endl;

    bool fixed_check_pass = true;
    int mismatch_count = 0;

    // --- 验证 Step 1: 检查固定点是否被篡改 ---
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            // 如果这个点是固定的 (不为 -1)
            if (fixed_grid[i][j] != -1) {
                if (grid[i][j] != fixed_grid[i][j]) {
                    if (mismatch_count < 5) { // 只打印前5个错误，防止刷屏
                        cerr << "⚠️ 违规: 位置 (" << i << "," << j << ") 应为 " 
                             << fixed_grid[i][j] << ", 但填入了 " << grid[i][j] << endl;
                    }
                    fixed_check_pass = false;
                    mismatch_count++;
                }
            }
        }
    }

    if (!fixed_check_pass) {
        cerr << "❌ [硬约束失败] 发现 " << mismatch_count << " 个固定点被错误修改！验证终止。" << endl;
        return 1; // 这是一个严重错误，直接退出
    } else {
        cout << "✅ [硬约束通过] 所有固定点数值正确。" << endl;
    }


    // --- 验证 Step 2: 统计行列冲突 ---
    int conflicting_rows = 0;
    int conflicting_cols = 0;

    // 检查行
    for (int i = 0; i < N; ++i) {
        vector<int> cnt(N, 0);
        bool conflict = false;
        for (int j = 0; j < N; ++j) {
            int v = grid[i][j];
            if (v < 0 || v >= N) {
                cerr << "❌ 错误: 发现非法数值 " << v << " (范围应为 0-" << N-1 << ")" << endl;
                return 1;
            }
            cnt[v]++;
            if (cnt[v] > 1) conflict = true;
        }
        if (conflict) conflicting_rows++;
    }

    // 检查列
    for (int j = 0; j < N; ++j) {
        vector<int> cnt(N, 0);
        bool conflict = false;
        for (int i = 0; i < N; ++i) {
            int v = grid[i][j];
            cnt[v]++;
            if (cnt[v] > 1) conflict = true;
        }
        if (conflict) conflicting_cols++;
    }

    // 5. 输出最终报告
    cout << "----------------------------------" << endl;
    cout << "📄 最终报告 (Final Report)" << endl;
    cout << "   - 冲突行数: " << conflicting_rows << endl;
    cout << "   - 冲突列数: " << conflicting_cols << endl;
    cout << "   - 总冲突值: " << (conflicting_rows + conflicting_cols) << endl;
    
    if (conflicting_rows == 0 && conflicting_cols == 0) {
        cout << "\n🎉 恭喜! 解是完美的拉丁方阵。" << endl;
    } else {
        cout << "\n⚠️ 解是合法的(满足固定点)，但不是最优的(存在冲突)。" << endl;
    }

    return 0;
}