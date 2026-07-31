import json
import matplotlib.pyplot as plt

def plot_single_mesh_results(file_path):
    # 1. Safely load the file, ignoring C++ std::cout text at the top
    with open(file_path, 'r') as f:
        lines = f.readlines()

    # Find where the actual JSON payload starts
    start_idx = 0
    for i, line in enumerate(lines):
        if line.strip().startswith('{'):
            start_idx = i
            break
            
    json_data = "".join(lines[start_idx:])
    data = json.loads(json_data)

    # 2. Extract benchmark times (Targeting the 5-run Mean)
    times = {}
    for bench in data.get('benchmarks', []):
        name = bench['name']
        
        # Google Benchmark repetitions output mean, median, stddev, and cv.
        # We explicitly skip everything except the 'mean' (average) or standard single runs.
        if 'median' in name or 'stddev' in name or 'cv' in name:
            continue

        time_ms = bench['cpu_time'] / 1e6 if bench.get('time_unit') == 'ns' else bench['cpu_time']
        
        if 'Randomized' in name:
            times['Randomized'] = time_ms
        elif 'Tipsify' in name:
            times['Tipsify'] = time_ms

    if 'Randomized' not in times or 'Tipsify' not in times:
        print("Error: Could not find benchmark data for both layouts.")
        return

    # Calculate Speedup
    t_rand = times['Randomized']
    t_tips = times['Tipsify']
    speedup = t_rand / t_tips

    # 3. Plotting the Bar Chart
    plt.figure(figsize=(8, 6), dpi=300)
    
    layouts = ['Randomized Layout\n(Baseline)', 'Tipsify Layout\n(Optimized)']
    execution_times = [t_rand, t_tips]
    colors = ['#e74c3c', '#2ecc71']

    bars = plt.bar(layouts, execution_times, color=colors, edgecolor='black', width=0.5)

    plt.ylabel('Decimation Time (ms) [Lower is Better]', fontsize=12, fontweight='bold')
    
    # Updated title to reflect the 5-run average
    plt.title('Deerhead.obj Simplification Acceleration\n(Average of 5 Runs)', fontsize=14, fontweight='bold', pad=15)
    plt.grid(axis='y', linestyle='--', alpha=0.7)

    # Add time labels on the bars
    for bar, t in zip(bars, execution_times):
        plt.text(bar.get_x() + bar.get_width()/2, bar.get_height() + (max(execution_times)*0.02), 
                 f"{t:.1f} ms", ha='center', va='bottom', fontweight='bold', fontsize=11)

    # Add Speedup Annotation
    plt.annotate(f"Speedup: {speedup:.2f}x Faster!", 
                 xy=(1, t_tips), xytext=(1, t_tips + (t_rand - t_tips)/2),
                 arrowprops=dict(facecolor='black', shrink=0.05, width=1.5, headwidth=8),
                 ha='center', fontsize=12, fontweight='bold', color='#27ae60',
                 bbox=dict(boxstyle="round,pad=0.3", fc="white", ec="#27ae60", lw=2))

    plt.tight_layout()
    plt.savefig('deerhead_speedup.png', dpi=300)
    print("✅ Saved 'deerhead_speedup.png'")
    plt.show()

if __name__ == '__main__':
    # Make sure this matches your generated JSON file name
    plot_single_mesh_results('results_exp2_deerhead.json')