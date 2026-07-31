import matplotlib.pyplot as plt
import numpy as np

def plot_hardware_counters():
    # 1. Data extracted directly from your 'perf stat' terminal output
    # Scaling down by 1,000,000 to display as "Millions of Misses"
    categories = ['L1 Cache Misses', 'Last-Level Cache (L3) Misses', 'Total Cache Misses']
    
    randomized_misses = [
        823742543 / 1e6,  # L1-dcache-load-misses
        196892449 / 1e6,  # LLC-load-misses
        1150576829 / 1e6  # cache-misses
    ]
    
    tipsify_misses = [
        614400296 / 1e6,  # L1-dcache-load-misses
        128186720 / 1e6,  # LLC-load-misses
        854679846 / 1e6   # cache-misses
    ]

    x = np.arange(len(categories))
    width = 0.35  # width of the bars

    # 2. Plotting the Bar Chart
    fig, ax = plt.subplots(figsize=(10, 6), dpi=300)
    
    rects1 = ax.bar(x - width/2, randomized_misses, width, label='Randomized Layout', 
                    color='#e74c3c', edgecolor='black')
    rects2 = ax.bar(x + width/2, tipsify_misses, width, label='Tipsify (Optimized)', 
                    color='#2ecc71', edgecolor='black')

    # 3. Chart Formatting
    ax.set_ylabel('Number of Hardware Cache Misses (Millions)', fontsize=12, fontweight='bold')
    ax.set_title('CPU Cache Wall Defeated:\nHardware Memory Stalls During Mesh Decimation', 
                 fontsize=14, fontweight='bold', pad=15)
    ax.set_xticks(x)
    ax.set_xticklabels(categories, fontsize=11, fontweight='bold')
    ax.legend(fontsize=11)
    ax.grid(axis='y', linestyle='--', alpha=0.7)

    # 4. Adding data labels and % drop annotations
    for i in range(len(categories)):
        # Label for Randomized
        ax.text(x[i] - width/2, randomized_misses[i] + 15, 
                f"{randomized_misses[i]:.1f}M", ha='center', va='bottom', fontweight='bold')
        
        # Label for Tipsify
        ax.text(x[i] + width/2, tipsify_misses[i] + 15, 
                f"{tipsify_misses[i]:.1f}M", ha='center', va='bottom', fontweight='bold')
        
        # Calculate and plot the percentage drop
        drop_pct = ((randomized_misses[i] - tipsify_misses[i]) / randomized_misses[i]) * 100
        
        # Draw an arrow and text showing the reduction
        ax.annotate(f" -{drop_pct:.1f}% ", 
                    xy=(x[i] + width/2, tipsify_misses[i]), 
                    xytext=(x[i] + width/2, tipsify_misses[i] + (randomized_misses[i] - tipsify_misses[i])/2),
                    ha='center', va='center', fontsize=11, fontweight='bold', color='white',
                    bbox=dict(boxstyle="round,pad=0.2", fc="#27ae60", ec="none"))

    fig.tight_layout()
    plt.savefig('hardware_cache_misses.png', dpi=300)
    print("✅ Saved 'hardware_cache_misses.png'")
    plt.show()

if __name__ == '__main__':
    plot_hardware_counters()