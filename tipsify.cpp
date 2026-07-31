#include <CGAL/Exact_predicates_inexact_constructions_kernel.h>
#include <CGAL/Surface_mesh.h>
#include <CGAL/Surface_mesh_simplification/edge_collapse.h>
#include <CGAL/Surface_mesh_simplification/Policies/Edge_collapse/Count_ratio_stop_predicate.h>
#include <benchmark/benchmark.h>
#include <vector>
#include <random>
#include <algorithm>
#include <CGAL/IO/OBJ.h>
// CGAL Type Definitions
typedef CGAL::Exact_predicates_inexact_constructions_kernel K;
typedef K::Point_3                                           Point_3;
typedef CGAL::Surface_mesh<Point_3>                          Surface_mesh;
namespace SMS = CGAL::Surface_mesh_simplification;

// -----------------------------------------------------------------------------
// 1. Tipsify Optimizer Class
// -----------------------------------------------------------------------------
class TipsifyOptimizer {
public:
    static std::vector<int> optimize(const std::vector<int>& indices, int num_vertices, int k = 16) {
        int num_triangles = indices.size() / 3;
        std::vector<std::vector<int>> A(num_vertices);
        for (int t = 0; t < num_triangles; ++t) {
            A[indices[t * 3 + 0]].push_back(t);
            A[indices[t * 3 + 1]].push_back(t);
            A[indices[t * 3 + 2]].push_back(t);
        }

        std::vector<int> L(num_vertices);
        for (int v = 0; v < num_vertices; ++v) L[v] = A[v].size();

        std::vector<int> C(num_vertices, 0);
        std::vector<bool> E(num_triangles, false);
        std::vector<int> D;
        D.reserve(indices.size()); 

        std::vector<int> output_indices;
        output_indices.reserve(indices.size());

        int s = k + 1; 
        int cursor = 0; 
        
        int f = 0;
        while (f < num_vertices && L[f] == 0) f++;

        while (f >= 0) {
            std::vector<int> N; 
            for (int t : A[f]) {
                if (!E[t]) {
                    E[t] = true; 
                    for (int j = 0; j < 3; ++j) {
                        int v = indices[t * 3 + j];
                        output_indices.push_back(v); 
                        D.push_back(v);              
                        
                        if (std::find(N.begin(), N.end(), v) == N.end()) N.push_back(v);
                        L[v]--; 
                        if (s - C[v] > k) {
                            C[v] = s;
                            s++;
                        }
                    }
                }
            }
            f = get_next_vertex(N, C, s, L, D, cursor, num_vertices, k);
        }
        return output_indices;
    }

private:
    static int get_next_vertex(const std::vector<int>& N, const std::vector<int>& C, int s, 
                               const std::vector<int>& L, std::vector<int>& D, 
                               int& cursor, int num_vertices, int k) {
        int best_candidate = -1;
        int max_priority = -1;
        for (int v : N) {
            if (L[v] > 0) { 
                int priority = 0;
                if (s - C[v] + 2 * L[v] <= k) priority = s - C[v]; 
                if (priority > max_priority) {
                    max_priority = priority;
                    best_candidate = v;
                }
            }
        }
        if (best_candidate == -1) best_candidate = skip_dead_end(L, D, cursor, num_vertices);
        return best_candidate;
    }

    static int skip_dead_end(const std::vector<int>& L, std::vector<int>& D, int& cursor, int num_vertices) {
        while (!D.empty()) {
            int d = D.back();
            D.pop_back();
            if (L[d] > 0) return d;
        }
        while (cursor < num_vertices) {
            if (L[cursor] > 0) return cursor;
            cursor++;
        }
        return -1;
    }
};

// -----------------------------------------------------------------------------
// 2. Mesh Helpers
// -----------------------------------------------------------------------------
// Generates a simple flat 3D grid of triangles
void generate_grid_mesh(int grid_size, std::vector<Point_3>& out_vertices, std::vector<int>& out_indices) {
    for (int i = 0; i < grid_size; ++i) {
        for (int j = 0; j < grid_size; ++j) {
            out_vertices.emplace_back(i, j, 0.0);
        }
    }
    for (int i = 0; i < grid_size - 1; ++i) {
        for (int j = 0; j < grid_size - 1; ++j) {
            int p00 = i * grid_size + j;
            int p10 = (i + 1) * grid_size + j;
            int p01 = i * grid_size + (j + 1);
            int p11 = (i + 1) * grid_size + (j + 1);

            out_indices.push_back(p00); out_indices.push_back(p10); out_indices.push_back(p11);
            out_indices.push_back(p00); out_indices.push_back(p11); out_indices.push_back(p01);
        }
    }
}

// Rebuilds CGAL mesh from raw buffers in exact memory order
Surface_mesh rebuild_cgal_mesh(const std::vector<Point_3>& vertices, const std::vector<int>& indices) {
    Surface_mesh sm;
    std::vector<Surface_mesh::Vertex_index> v_indices(vertices.size());
    for (size_t i = 0; i < vertices.size(); ++i) {
        v_indices[i] = sm.add_vertex(vertices[i]);
    }
    for (size_t i = 0; i < indices.size(); i += 3) {
        sm.add_face(v_indices[indices[i]], v_indices[indices[i+1]], v_indices[indices[i+2]]);
    }
    return sm;
}

// -----------------------------------------------------------------------------
// 3. Benchmarks
// -----------------------------------------------------------------------------
static void BM_Simplification_Randomized(benchmark::State& state) {
    int grid_size = state.range(0);
    std::vector<Point_3> vertices;
    std::vector<int> indices;
    generate_grid_mesh(grid_size, vertices, indices);

    // Shuffle triangles (simulate worst-case layout)
    std::mt19937 g(42);
    std::vector<int> triangle_ids(indices.size() / 3);
    for (size_t i = 0; i < triangle_ids.size(); ++i) triangle_ids[i] = i;
    std::shuffle(triangle_ids.begin(), triangle_ids.end(), g);
    
    std::vector<int> randomized_indices;
    for (int t_id : triangle_ids) {
        randomized_indices.push_back(indices[t_id * 3]);
        randomized_indices.push_back(indices[t_id * 3 + 1]);
        randomized_indices.push_back(indices[t_id * 3 + 2]);
    }

    for (auto _ : state) {
        state.PauseTiming();
        Surface_mesh sm = rebuild_cgal_mesh(vertices, randomized_indices);
        SMS::Count_ratio_stop_predicate<Surface_mesh> stop(0.5); // Reduce by 50%
        state.ResumeTiming();

        // Time the simplification algorithm!
        int collapsed = SMS::edge_collapse(sm, stop);
        benchmark::DoNotOptimize(collapsed);
    }
}

static void BM_Simplification_Tipsify(benchmark::State& state) {
    int grid_size = state.range(0);
    std::vector<Point_3> vertices;
    std::vector<int> indices;
    generate_grid_mesh(grid_size, vertices, indices);

    // Shuffle, then apply Tipsify optimizer!
    std::mt19937 g(42);
    std::vector<int> triangle_ids(indices.size() / 3);
    for (size_t i = 0; i < triangle_ids.size(); ++i) triangle_ids[i] = i;
    std::shuffle(triangle_ids.begin(), triangle_ids.end(), g);
    
    std::vector<int> randomized_indices;
    for (int t_id : triangle_ids) {
        randomized_indices.push_back(indices[t_id * 3]);
        randomized_indices.push_back(indices[t_id * 3 + 1]);
        randomized_indices.push_back(indices[t_id * 3 + 2]);
    }

    std::vector<int> optimized_indices = TipsifyOptimizer::optimize(randomized_indices, vertices.size(), 24);

    for (auto _ : state) {
        state.PauseTiming();
        Surface_mesh sm = rebuild_cgal_mesh(vertices, optimized_indices);
        SMS::Count_ratio_stop_predicate<Surface_mesh> stop(0.5); // Reduce by 50%
        state.ResumeTiming();

        // Time the simplification algorithm!
        int collapsed = SMS::edge_collapse(sm, stop);
        benchmark::DoNotOptimize(collapsed);
    }
}

// Scale test grid from 100x100 to 500x500 (approx 20,000 to 500,000 triangles)
BENCHMARK(BM_Simplification_Randomized)->RangeMultiplier(2)->Range(100, 400)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_Simplification_Tipsify)->RangeMultiplier(2)->Range(100, 400)->Unit(benchmark::kMillisecond);

int main(int argc, char** argv) {
    std::cout << "--- Exporting 3D Meshes for Visualization ---" << std::endl;
    
    std::vector<Point_3> vertices;
    std::vector<int> indices;
    generate_grid_mesh(100, vertices, indices); // Small grid for quick 3D viewing

    // 1. Build and export the original mesh
    Surface_mesh original_mesh = rebuild_cgal_mesh(vertices, indices);
    CGAL::IO::write_polygon_mesh("mesh_original.obj", original_mesh);
    std::cout << "Saved: mesh_original.obj (~20,000 triangles)" << std::endl;

    // 2. Simplify by 50% and export the result
    SMS::Count_ratio_stop_predicate<Surface_mesh> stop(0.5);
    SMS::edge_collapse(original_mesh, stop);
    CGAL::IO::write_polygon_mesh("mesh_simplified_50pct.obj", original_mesh);
    std::cout << "Saved: mesh_simplified_50pct.obj (~10,000 triangles)\n" << std::endl;

    std::cout << "--- Starting Google Benchmark ---" << std::endl;
    ::benchmark::Initialize(&argc, argv);
    if (::benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;
    ::benchmark::RunSpecifiedBenchmarks();
    ::benchmark::Shutdown();
    return 0;
}