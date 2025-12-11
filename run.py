import subprocess
import os
import sys
import time

# --- 1. 配置区域 ---
SOURCE_FILE = "gemini.cpp"       # C++ 源代码文件名
EXE_NAME = "gemini"                 # 编译生成的可执行文件名 (Mac下通常不需要.exe后缀)
INPUT_DIR = os.path.join("data", "LSC", "in")   # 输入文件夹
OUTPUT_DIR = os.path.join("data", "LSC", "out") # 输出文件夹
TIME_LIMIT = "60"                # 题目要求的时间限制 (秒)
SEED = "12345"                   # 随机种子

# --- 2. 编译函数 ---
def compile_cpp():
    print(f"🔨 正在编译 {SOURCE_FILE} ...")
    
    # 检查源文件是否存在
    if not os.path.exists(SOURCE_FILE):
        print(f"❌ 错误: 找不到源文件 {SOURCE_FILE}")
        print("请确认你已将 gemini.cpp 放在脚本同级目录下。")
        sys.exit(1)

    # 编译命令: g++ -O3 -o lsc gemini.cpp
    # -O3 表示开启最高级优化，这对你的算法速度至关重要
    compile_cmd = ["g++", "-O3", "-o", EXE_NAME, SOURCE_FILE]
    
    try:
        result = subprocess.run(compile_cmd, capture_output=False) # 直接输出编译器报错信息
        
        if result.returncode == 0:
            print(f"✅ 编译成功! 生成可执行文件: ./{EXE_NAME}")
            print("-" * 50)
        else:
            print("❌ 编译失败，请检查 C++ 代码错误。")
            sys.exit(1) # 编译失败直接退出，不运行测试
            
    except FileNotFoundError:
        print("❌ 错误: 未找到 g++ 编译器。请确保已安装 Xcode Command Line Tools。")
        sys.exit(1)

# --- 3. 批量运行函数 ---
def run_batch():
    # 确保输出目录存在
    if not os.path.exists(OUTPUT_DIR):
        os.makedirs(OUTPUT_DIR)
        print(f"📂 创建输出目录: {OUTPUT_DIR}")

    print(f"{'Case':<6} | {'Status':<10} | {'Time':<8} | {'Result (from stderr)':<50}")
    print("-" * 85)

    # 构造运行命令的前缀: ./lsc 时间 种子
    # 注意: 在 Mac/Linux 上运行当前目录程序必须加 ./
    run_cmd_base = [f"./{EXE_NAME}", TIME_LIMIT, SEED]

    for i in range(10): # 跑 0 到 9
        input_file = os.path.join(INPUT_DIR, f"{i}.txt")
        output_file = os.path.join(OUTPUT_DIR, f"{i}.txt")
        
        # 检查输入文件是否存在
        if not os.path.exists(input_file):
            print(f"{i:<6} | {'Missing':<10} | {'-':<8} | File not found: {input_file}")
            continue

        try:
            with open(input_file, 'r') as fin, open(output_file, 'w') as fout:
                start_t = time.time()
                
                # 运行可执行文件
                process = subprocess.run(
                    run_cmd_base, 
                    stdin=fin,      # 重定向输入 < input.txt
                    stdout=fout,    # 重定向输出 > output.txt
                    stderr=subprocess.PIPE, # 捕获标准错误 (用于获取你的统计信息)
                    text=True       # 自动将输出解码为字符串
                )
                
                end_t = time.time()
                elapsed = end_t - start_t
                
                # 提取 stderr 的最后一行作为摘要
                logs = process.stderr.strip().split('\n')
                # 过滤掉空行，找最后一行有效信息
                summary_line = logs[-1] if logs else "No stderr output"
                
                status = "Done" if process.returncode == 0 else "Error"
                
                print(f"{i:<6} | {status:<10} | {elapsed:.2f}s   | {summary_line}")

        except Exception as e:
            print(f"{i:<6} | {'Fail':<10} | {'-':<8} | {str(e)}")

# --- 4. 主程序 ---
if __name__ == "__main__":
    compile_cpp() # 先编译
    run_batch()   # 再运行