import numpy as np
import matplotlib.pyplot as plt
import os

def load_obj_vertices(filepath):
    if not os.path.exists(filepath):
        print(f"Error: {filepath} not found.")
        return np.array([])
    
    vertices = []
    with open(filepath, 'r') as f:
        for line in f:
            if line.startswith('v '):
                parts = line.strip().split()
                vertices.append([float(parts[1]), float(parts[2]), float(parts[3])])
    return np.array(vertices)

# Load the generated meshes
print("Loading simplified meshes...")
v_rand = load_obj_vertices("deer_result_random.obj")
v_tips = load_obj_vertices("deer_result_tipsify.obj")

if len(v_rand) == 0 or len(v_tips) == 0:
    print("Meshes not found. Make sure you ran the C++ code first!")
    exit()

# Subsample points so matplotlib doesn't freeze (showing ~25,000 points)
np.random.seed(42)
sample_size = min(25000, len(v_rand), len(v_tips))
v_rand_sample = v_rand[np.random.choice(len(v_rand), sample_size, replace=False)]
v_tips_sample = v_tips[np.random.choice(len(v_tips), sample_size, replace=False)]

# Plotting Side-by-Side
print("Generating 3D comparison...")
fig = plt.figure(figsize=(14, 7), dpi=300)

# Randomized Result
ax1 = fig.add_subplot(121, projection='3d')
ax1.scatter(v_rand_sample[:, 0], v_rand_sample[:, 1], v_rand_sample[:, 2], 
            c='#e74c3c', s=0.1, alpha=0.5)
ax1.set_title(f'Randomized Memory Layout\n(50% Decimated)', fontweight='bold', fontsize=14)
ax1.set_axis_off()

# Tipsify Result
ax2 = fig.add_subplot(122, projection='3d')
ax2.scatter(v_tips_sample[:, 0], v_tips_sample[:, 1], v_tips_sample[:, 2], 
            c='#2ecc71', s=0.1, alpha=0.5)
ax2.set_title(f'Tipsify Memory Layout\n(50% Decimated)', fontweight='bold', fontsize=14)
ax2.set_axis_off()

# Force equal aspect ratio based on data limits to prevent stretching
def set_axes_equal(ax, pts):
    max_range = np.array([pts[:,0].max()-pts[:,0].min(), 
                          pts[:,1].max()-pts[:,1].min(), 
                          pts[:,2].max()-pts[:,2].min()]).max() / 2.0
    mid_x = (pts[:,0].max()+pts[:,0].min()) * 0.5
    mid_y = (pts[:,1].max()+pts[:,1].min()) * 0.5
    mid_z = (pts[:,2].max()+pts[:,2].min()) * 0.5
    ax.set_xlim(mid_x - max_range, mid_x + max_range)
    ax.set_ylim(mid_y - max_range, mid_y + max_range)
    ax.set_zlim(mid_z - max_range, mid_z + max_range)

set_axes_equal(ax1, v_rand_sample)
set_axes_equal(ax2, v_tips_sample)

plt.tight_layout()
plt.savefig('deerhead_visual_comparison.png', dpi=300, bbox_inches='tight')
print("✅ Saved 'deerhead_visual_comparison.png'")
plt.show()