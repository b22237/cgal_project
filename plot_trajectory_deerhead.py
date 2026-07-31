import numpy as np
import matplotlib.pyplot as plt
import os

def load_obj_centroids(filepath):
    vertices = []
    centroids = []
    
    if not os.path.exists(filepath):
        print(f"Error: {filepath} not found.")
        return np.array([])

    with open(filepath, 'r') as f:
        for line in f:
            if line.startswith('v '):
                parts = line.strip().split()
                vertices.append([float(parts[1]), float(parts[2]), float(parts[3])])
            elif line.startswith('f '):
                parts = line.strip().split()
                # Extract vertex indices (handling "v/vt/vn" format if present)
                v0 = int(parts[1].split('/')[0]) - 1
                v1 = int(parts[2].split('/')[0]) - 1
                v2 = int(parts[3].split('/')[0]) - 1
                
                # Calculate the 3D center of this triangle
                c = (np.array(vertices[v0]) + np.array(vertices[v1]) + np.array(vertices[v2])) / 3.0
                centroids.append(c)
                
    return np.array(centroids)

# 1. Load the real 3D mesh centroids
print("Loading deerhead.obj...")
centroids = load_obj_centroids("deerhead.obj")

if len(centroids) == 0:
    exit()

# To prevent matplotlib from freezing and to make the plot readable, 
# we will trace the path of the first 1,500 triangles in memory.
subset_size = min(1500, len(centroids))

# 2. Simulate Randomized Layout
np.random.seed(42)
random_order = np.random.permutation(len(centroids))
random_centroids = centroids[random_order][:subset_size]

# 3. Simulate a Localized Layout (Visual proxy for Tipsify/Space-Filling Curves)
# Sorting points spatially by their axes groupings creates contiguous 3D patches
optimized_order = np.lexsort((centroids[:, 2], centroids[:, 1], centroids[:, 0]))
optimized_centroids = centroids[optimized_order][:subset_size]

# 4. Plotting the 3D Trajectories
print("Generating 3D plot (this may take a few seconds)...")
fig = plt.figure(figsize=(14, 7), dpi=300)

# Random Plot
ax1 = fig.add_subplot(121, projection='3d')
ax1.plot(random_centroids[:, 0], random_centroids[:, 1], random_centroids[:, 2], 
         color='#e74c3c', alpha=0.3, lw=0.5)
ax1.scatter(random_centroids[:, 0], random_centroids[:, 1], random_centroids[:, 2], 
            color='black', s=1)
ax1.set_title(f'Randomized Memory Layout\n(First {subset_size} Triangles = Cache Misses)', fontweight='bold')
ax1.set_axis_off() # Hide grid for cleaner 3D look

# Optimized Plot
ax2 = fig.add_subplot(122, projection='3d')
ax2.plot(optimized_centroids[:, 0], optimized_centroids[:, 1], optimized_centroids[:, 2], 
         color='#3498db', alpha=0.8, lw=1.0)
ax2.scatter(optimized_centroids[:, 0], optimized_centroids[:, 1], optimized_centroids[:, 2], 
            color='black', s=1)
ax2.set_title(f'Optimized Localized Layout\n(First {subset_size} Triangles = Cache Hits)', fontweight='bold')
ax2.set_axis_off()

plt.tight_layout()
plt.savefig('deerhead_memory_trajectory.png', dpi=300, bbox_inches='tight', transparent=False)
print("✅ Saved 'deerhead_memory_trajectory.png'")
plt.show()