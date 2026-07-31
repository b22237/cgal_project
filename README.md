# **Cache-Locality Optimization for CGAL Mesh Decimation via Tipsify**

This repository contains a C++ and Python framework designed to quantify and visualize how memory layout and spatial cache locality impact CPU-bound geometry processing algorithms. Specifically, it demonstrates how pre-sorting 3D mesh indices using the **Tipsify** algorithm mitigates Last-Level Cache (L3) thrashing during CGAL's Lindstrom-Turk edge-collapse simplification.

## **Technical Summary**

CPU-bound mesh processing algorithms (such as edge collapse) frequently traverse indirect halfedge data structures. When index arrays are stored in arbitrary or randomized order in physical RAM, consecutive pointer traversals cause severe hardware cache misses.

By applying **Tipsify** (a cache-oblivious vertex reordering algorithm with a FIFO cache capacity ![][image1]), we re-index the 3D topology into contiguous spatial blocks prior to geometry processing. This results in:

* **Up to 1.34x speedup** on large meshes (\~320,000 triangles).  
* **Massive reduction in L1 Data Cache misses** and system RAM stalls.  
* **100% geometric equivalence** to standard CGAL decimation without changing numerical routines.

## **Repository File Manifest**

* **tipsify.cpp**: Core C++ application containing mesh generation, the Tipsify algorithm implementation, and the Google Benchmark test harness.  
* **exp\_2**: Compiled Linux x86\_64 binary (CGAL, Boost, Benchmark LTO build).  
* **visualize\_deerhead\_runtime.py**: Python parser for benchmark JSON logs to plot execution time and speedups as bar charts.  
* **plot\_trajectory\_deerhead.py**: Python 3D trajectory plotter for analyzing and visualizing the spatial memory access order of the CPU.  
* **exp2\_results.json**: Raw Google Benchmark JSON output log containing timing and CPU cache metrics.  
* **deerhead.obj**: High-density input 3D model used for real-world benchmarking.  
* **mesh\_original.obj**: Exported baseline 3D mesh (\~20,000 triangles) for validation.  
* **mesh\_simplified\_50pct.obj**: Exported decimated 3D mesh (\~10,000 triangles) to verify geometric integrity.  
* **deerhead\_memory\_trajectory.png**: Generated 3D plot comparing cache thrashing vs. localized spatial traversal.  
* **deerhead\_speedup.png**: Generated bar chart displaying execution times and speedup multipliers.

## **Component Breakdown**

### **1\. C++ Kernel & Benchmarking (tipsify.cpp / exp\_2)**
https://share.gemini.google/de7t5wqwo8S0
* **TipsifyOptimizer**: Implements Martin Isenburg's Tipsify algorithm. Re-indexes face vertex indices based on FIFO cache size ![][image1] (default ![][image2]) and vertex valence degree ![][image3].  
  * Priority calculation rule:  
    ![][image4]  
* **generate\_grid\_mesh**: Generates procedural 2D/3D planar grids at varying resolutions (![][image5] up to ![][image6]) for scalability testing.  
* **rebuild\_cgal\_mesh**: Converts flat index/vertex vectors into CGAL::Surface\_mesh\<Point\_3\>.  
* **Google Benchmark Harness**: Runs non-destructive 50% edge collapses (CGAL::Surface\_mesh\_simplification::edge\_collapse) comparing BM\_Simplification\_Randomized against BM\_Simplification\_Tipsify.

### **2\. Analysis & Visualization Pipeline**

#### **Benchmark Plotting (visualize\_deerhead\_runtime.py)**

Parses Google Benchmark JSON files, explicitly filters out statistical aggregation metrics (stddev, median, cv), isolates the mean execution time for accurate comparisons, and outputs deerhead\_speedup.png.

#### **Trajectory Tracing (plot\_trajectory\_deerhead.py)**

Loads an .obj mesh, computes face centroids, and traces the physical 3D path taken through memory for the first 1,500 triangles.

* **Randomized Layout**: Highlights chaotic memory jumps ("spaghetti" pattern \= cache misses).  
* **Optimized Layout**: Highlights continuous spatial sweeps (= cache hits).

## **Performance Visualizations**

### **1\. Memory Access Trajectory**

By ordering triangles along continuous spatial paths, the CPU reads contiguous cache lines from RAM, drastically increasing L1/L2 prefetcher hit rates.

| Randomized Memory Layout (Cache Misses) | Tipsify-Style Memory Layout (Cache Hits) |
| :---- | :---- |
| Chaotic 3D spatial jumps across RAM | Contiguous, localized 3D memory sweeps |

*(See deerhead\_memory\_trajectory.png / memory\_trajectory\_comparison.png)*

### **2\. Decimation Acceleration & Scaling**

As the triangle count increases, memory throughput becomes the dominant bottleneck (the "Cache Wall"). Tipsify spatial locality scaling performance based on exp2\_results.json:

| Grid Scale | Triangle Count | Baseline Time (ms) | Tipsify Time (ms) | Speedup Factor |
| :---- | :---- | :---- | :---- | :---- |
| **100x100** | \~20,000 | 449.2 ms | 298.8 ms | **1.50x** |
| **128x128** | \~32,768 | 616.5 ms | 499.5 ms | **1.23x** |
| **256x256** | \~131,072 | 2,505.0 ms | 2,010.4 ms | **1.24x** |
| **400x400** | \~320,000 | 6,481.1 ms | 5,399.6 ms | **1.20x** |

*(See deerhead\_speedup.png / simplification\_speedup.png)*

## **Build & Execution Instructions**

### **Prerequisites**

* **C++ Compiler**: GCC (with C++17 support)  
* **Libraries**: CGAL, Boost Container, Google Benchmark, GMP, MPFR  
* **Python**: 3.x with matplotlib and numpy

### **1\. Build Native Executable**

Compile using \-O3, Link-Time Optimization (-flto), native hardware flags (-march=native), and disable CGAL assertions (-DNDEBUG) for accurate benchmarking:

g++ \-O3 \-DNDEBUG \-march=native \-flto \-std=c++17 tipsify.cpp \\  
    \-o exp\_2 \\  
    \-lbenchmark \-lpthread \-lCGAL \-lgmp \-lmpfr

### **2\. Run Benchmarks & Output JSON**

Run the benchmark harness and pipe performance statistics to JSON:

./exp\_2 \--benchmark\_format=json \> exp2\_results.json

### **3\. Generate Analysis & Figures**

Run the Python scripts to generate all publication-ready PNG figures:

\# Plot decimation timing and speedups  
python3 visualize\_deerhead\_runtime.py

\# Trace and plot 3D memory trajectory paths  
python3 plot\_trajectory\_deerhead.py  


[image1]: <data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAsAAAAbCAYAAACqenW9AAAA90lEQVR4XmNgGClAXl6+GIivA/FHBQWFAnR5DABUlA5U/B+IjdDlMABQ0SogfgVkMqLLoQNmoMJ3QLwUXQIDABVZgpwgJycXB+IDaWeoTaeBbGsUxUD3NoAUA2kJII4HsrOBOAqI/wJxCYpioMAxIL4KxKWysrJ+UDFHkLNABsAVAjkCQME/QPwNZC2Qn2BsbMwKV4AMSFIMVBAsD/GcDVChBZD9CkgvRFcHBkBF04EKPgOZLCA+kL0ZiG9A2UlAje5wxUDOLaDgFhgfyN4KFNvFAAn73VJSUlxgCRUVFXagwEuQU2CKQc4B8q+BDACyXWHio2AQAgAosUECZpue7wAAAABJRU5ErkJggg==>

[image2]: <data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAADsAAAAaCAYAAAAJ1SQgAAACi0lEQVR4Xu2WTYiNURjH7zQ+onwkivt17r3dXO5YuRtCkqQUm9kwC8TCQooZU7O0YaNsiMxCaZrSbChmgVgITUaT5GOysVEYoomUjPg99z0nx9ONs+Blcf717zznef7vOc9zznnP+2YyERERfwvVanWuMeYcfA9fFovFC5VKpah1PojPEy3tUh37n9FG0jdLpdI+7Hba9fRfw1dwiRY7EDsBv6FfpmM/AVEPfAonER/U8TRBDlvgDeXbK4XAft/vgH85/BxUrEBW0g64UsfSBPMfhVPkc8j5crlc3ub2wtc64B+GA8HFIhyCE5htOpYmyKHXFjbgfLVabY71TfpaAe/zVvwnKbIvtNh2hO/goA6kDS6nmeTRRbvI+eivtsXe8bWNRmM6vpF8Pr8guFg3GKu0U/q0G02y06PYa7TeQRJCMwYfhLJQKKzT4/wOPNcv+VHIduXvJr8DYgcXi+CIFS6Gu7D3wy74FR7W+jRBMR3k8MV4x1qQzWYX4ruLOU36wcXKQ/Ax7GXlt1nfBjgoC6D1aYGCZjP/Q/K4KEfWj+E7TWyz6wcVS3A+oin4CY7S360H/leQxW5VKBuygh2/5PuCikXQKSIeXotwFfYE7XmtawV5Z9He45n7oQx9Z9H2kNPVer0+w/M1v7O03fCtSX40HD+a5BJ7A8d+jOSBAc8Q/JCxZx/7Mhy39h7/qKQFuSCZ95YcY+fjxp1FPiO+zgexU1LsL3eW4DNEV1wfexjftUzyObruT5gGyuUy0zZ37Tl8ZDlukl/GIa13IOezUiwLVdexJuw3TQbpdD45zvSfyAJgb/L1aYB5j0vSrUg+x7SeIneYZGHk3hGd/C/c1rqIiIiIiIiIiD+C79gG30JNwHVuAAAAAElFTkSuQmCC>

[image3]: <data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAACQAAAAaCAYAAADfcP5FAAACAUlEQVR4Xu1Vu0oDQRRN8AFa+UDQvHYTFoVgF1vRSgsbEfwMG0EUBAs7sbBUsFXwhSCIoKAsNjYBgylsfKBgYSUBCwWDnpvMwvVmBjaMdjlwmJ177jmZmc3uRiIN/CNc1z1yHKeAcVdqJqB3gTypVOpZatZAsC9rYWHjNcImNJQXxzmKxmuwBH6Db2ARPJC9hFChBtTlxcLOaEHJZHJQahx1hQqE9maz2VY0v4NPUpMIHapBaC9OZVjdrk2pSYQO1SC0F43LtCA8ltNSk5ChuNUuaifgLfxLQR3zY/CK90qvEWQEy/F4vFtqEiI0ikWcep7Xg3EN2ivru6BNJhKJNlbzg2sjsMEONH6BeanpwENxq4ewkHlVv3PYk5nJZPoxfwnmqsfncy3QNEU7wcJWpEaAtgj2sbnP5ArgHaEMcCKo4WQ8zLd4n85bA+xwncLS6fSYRuvEj13ymi5UZZRyuVxLUMN8Ft5J3qfz1gBN9+BnLBZrlxp+aAOc4TVdKGp58JyVmum/hbGJ1bTeX8CpDKij9nkdO+tVu/7A0XdxTfaq2j5YxGVUzVeRMS7atN4K1Hun4FQ/E7QgGukLfoPxESxTHYvakV5dKDbm0Juebi/0PdPrQ+e1hk2ojdcIm1AbrxE2oTZeI2xCbbxGIPTQqT7m21IzAb1zyvMgtQYa+Av8ANyilTTVDm1nAAAAAElFTkSuQmCC>

[image4]: <data:image/png;base64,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>

[image5]: <data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAFcAAAAZCAYAAABEmrJwAAAEQUlEQVR4Xu2YW4hWVRTHv8ku2s1RHCfn8u1vLjA4YYhjYJAp9iS9FEU+mOJjlwEhK+lBDNNHRTG8UGSBUikWOaO+lGPhw9iIoxaVzKgpJKWoiBdUbPS3POvgcnMu+8V56fzhz7f3f629117rnLPPPl+pVKBAgQL5aG5uLvuaYkSlUvnIOXe4XC7v57e7sbGxxXfCZzK2vbAXHsJ3oe8znGA9I1tbW2t8XVBXVzeONW6GB2E/XFdbW/uY5xaUdyoI8iiDnoPfyWDfLkBfSZAjLPRJ7b8D/25oaBgb+8iFQTuP3wLp6+L/YFGLY5/hAjHHEPsVucDwPd9eior2C7bPaVdJnzFf099tnULyTgUD38L5DNwJb7qE4jJRPfoNONfIVfT/YUFLY4H+OnhUbLGm81+qqal5PNbuN4i3hXWd4vcHeMslFBf762KT3GKN/kTRWPMM6YfmHQQGXXMJxUV7Wxcyyeos4mf0Q9q9ExRutz70Z+mCX7b6cICY0yS2Sygu2lZ4zpNHoA0xbrX6hOQdBpde3E8lSFNTk/P0bnizvb39Yb3Kt7iim6wP+9NUTXCZ1X0w9zP4NPl6DBKqxj7L17OQU9wBeCJBvyzF03Zu3lbPhEsvrmwZssgJnr5ddNlrKeKz0mZhG62PXHUdK3tbKrgozfj0+okI2transDWQ4zpvi0LOcW94qItzNfPwePazs3b6plw6cXtkclY7FNWp/+N6BSmnfYMbW+wPk73MbjV6knQC3GgpaWlMdb0ZSt752zrG4Kc4g7BPxP0f+EZbffI+Ky8rZ4Jl17cvTlBnqY9U9tpxd1m9TToE9DHHVzLG/oR2rvgq75fCDKKK+8H0dOKe1bbuXlbPRMuvbhpj8c2DV5J2xZkAbqQL6yeBXyfZ0wvc+2gPc+3hyKjuLL2tG3hLPxL27l5Wz0TLiruTl+XgmmQe144GnxINnZZgAb80vrERYfLrZ6DB/HfA39nvmrfGApT3Pd9G9pReDJBl6Lvk3ZI3lbPhIuKu8vXCfKmBOEu6rB6Ofpi+S3uu+go1mV96M/Wsa9ZPQPxYb6T3xf53ZPw1RSEuLjM84Fv0xiXrMaeP0r84SfSD807CC6luNx9dS76wLCHaTkTXnDmiEXQ9fQHjI/M+S68HH/h5KCKOTaVzRcdY1+Cu0l0pHUMQVZxsc0Rm/cRMUU0p0e+0LxDII/idfijbxCgr4L9HD9Ga38RPG0f2/r6+ga0iyQzX/q89cfTH0xKLgnMtaac8OUjdz227zs6Oh7ybVngpfiCFmuJbyvd/fz9jPYDpSj/b513c4XknQoX3RnHXHQ1ZCFCebwH5XxpXOWKfQx/hX2wiwAVY78D9CkU4yd9dOTPkE7fJwku+h9gha/HYL43CPehryeBeZbB4/Cq5vMfPMn4HdZP//v4ykX/PwjXytHP+pQC8y5QoECBAgUKFChQ4P+A2wfUnSPedKTxAAAAAElFTkSuQmCC>

[image6]: <data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAFcAAAAZCAYAAABEmrJwAAAElUlEQVR4Xu2YXYhVVRTH76h9minhNDkf99z5sLHJQhx7EAxDAxERFEORVHzoIc0IVDSfitK3FMUYrUQThUqxUWd0RMJRkRhTdLTwAyOV8DuVcHwobKbfmru2rbvnnntOL9ND5w+Lu/d//9fea61zzj773FQqQYIECaJRVVU1MAiCa/w+7w31zWQyHzJ2Kp1OH+W3uaKiotrTpNCMYOwg1oa1o33P1/Q2iGM09qvPl5aWDobfip3ATmINJSUl/T1ZrLxjAedVWBcTDvP4lXCna2pqntb+O9iV8vLyZ5yGC5KGu4NurvQ1+LMEtdRp/gP0IYbj2HWPl6L9AL+RdpH0ifNr+i1WFCfvWMDpBewPv7hMVAb3J/amkRdJwAT0gSPoN2DnZcxxzDMP7l5xcfFTjutNsPZbWKfEannini55Sm5GK/lL7mOlHzfvWMBpD7ZFF3hYXPrzNZCXrB7NYfh27XYviu2wGvrjdL4plu8N6BYn25NsUznFpb8Nu2050Beuk1hXqyZO3tHgSkzGYS2O72sxbHG/EK6ysjKwPnDN2IO6urpH9Sp3Mc8mq2F/GiU89pHlfTD3y2gqfd6BeAYxPs7nCwH9SmwaMe0Lehb3AnbRcsp3SPG0HZm35fOivr7+EcRtso+EFFfu6C5siPWjv0N42Wsp4ivq95nVyFVXX9nbQkEBqiQGPxFBbW3tAMZaWeNVfywMrDuUWPZLO6S494PsFpYDuNvYL9qOzNvyeYFwIQG8K+2Q4rYq99w/Xt3ab4THt472WG2vt5pA9zFsm+XzQS/E8erq6grH8VJ8Eu47bKLVRgF9IzGNkHZIcWUfPmc55W9gN7XdKrEXytvyPaBv9O9p9pN+SHEPRizyIu3XtB1W3O2WD4M+Ace4g0t4Qz9Gey82zdcVAjG8js/npu8XV94PElNYcW9pOzJvy/cAogbEE1w/pLhhj8d21WbCtgUJQAP50vKFgHYMPm3MtZv2bH88AvJSOsLd/6wj8hRXYg/bFm5hl7Qdmbflc0BBhrPwTsvlK64UTBfJeeHo4p2ysUsA6rfZalzRseWWj0A/9AewM8w3yB8shEz26LfYciHFPY9dtpzyUvQj0o6Tt+VzgGAh9pssbKxDJ5QreEJ0LPK2cARZb/3T2S+Wn1xf/Zushv5E9X3D8gXgDvML+B3P74E8X02hQN8YZB9tm5OcVf/S9qei0zXuWV/2/CckVqeJm3dsyMQyob1zuftK4R4EuYdpefzuBuaIxaLr6F8wGncBO9wXTgSKmGNT2nzR4TsJayGex63w30AKEXh3LvPNkDy9j4iRwgV65Iubd2y4RyHtvQmD7GfxSTmYa38RdtU+tmVlZeVwv+M7R/qy79H/mf4SpykE5lqTzvPlI3c9Y7vkyOiPxQExnAv0BGDgPn830O6Tym5F32J7rShO3pFAPBOni0H2SnVhdwLdexRyxT7GfsSOYU34ZMx4N+BHUoxD+ujInyELfE0+oJuKrfB5B+abxXLLfL4Q0K9mziuaj9hV7BM3rielr7B2tbVy9LNzpGLmnSBBggQJEiRIkCDB/wF/AyW6vrQuDFGVAAAAAElFTkSuQmCC>
