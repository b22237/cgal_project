#include <CGAL/Exact_predicates_inexact_constructions_kernel.h>
#include <CGAL/Surface_mesh.h>
#include <CGAL/Surface_mesh_simplification/edge_collapse.h>
#include <CGAL/Surface_mesh_simplification/Policies/Edge_collapse/Edge_count_ratio_stop_predicate.h>
#include <CGAL/Polygon_mesh_processing/triangulate_faces.h>
#include <CGAL/IO/OBJ.h>
#include <benchmark/benchmark.h>
#include <vector>
#include <random>
#include <algorithm>
#include <iostream>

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
// 2. Mesh Loaders & Helpers
// -----------------------------------------------------------------------------
bool load_obj_mesh(const std::string& filename, std::vector<Point_3>& out_vertices, std::vector<int>& out_indices) {
    Surface_mesh sm;
    if (!CGAL::IO::read_polygon_mesh(filename, sm)) {
        return false;
    }
    
    CGAL::Polygon_mesh_processing::triangulate_faces(sm);
    
    out_vertices.clear();
    out_vertices.reserve(sm.number_of_vertices());
    for (auto v : sm.vertices()) {
        out_vertices.push_back(sm.point(v));
    }
    
    out_indices.clear();
    out_indices.reserve(sm.number_of_faces() * 3);
    for (auto f : sm.faces()) {
        auto h = sm.halfedge(f);
        for (int i = 0; i < 3; ++i) {
            out_indices.push_back(static_cast<int>(sm.target(h)));
            h = sm.next(h);
        }
    }
    return true;
}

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
// 3. Benchmarks on Real Dataset
// -----------------------------------------------------------------------------
static void BM_Simplification_Randomized(benchmark::State& state) {
    std::vector<Point_3> vertices;
    std::vector<int> indices;
    if (!load_obj_mesh("deerhead.obj", vertices, indices)) {
        state.SkipWithError("Failed to load deerhead.obj");
        return;
    }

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
        SMS::Edge_count_ratio_stop_predicate<Surface_mesh> stop(0.5); 
        state.ResumeTiming();

        int collapsed = SMS::edge_collapse(sm, stop);
        benchmark::DoNotOptimize(collapsed);
    }
}

static void BM_Simplification_Tipsify(benchmark::State& state) {
    std::vector<Point_3> vertices;
    std::vector<int> indices;
    if (!load_obj_mesh("deerhead.obj", vertices, indices)) {
        state.SkipWithError("Failed to load deerhead.obj");
        return;
    }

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
        SMS::Edge_count_ratio_stop_predicate<Surface_mesh> stop(0.5); 
        state.ResumeTiming();

        int collapsed = SMS::edge_collapse(sm, stop);
        benchmark::DoNotOptimize(collapsed);
    }
}

// 5-Run Averages
BENCHMARK(BM_Simplification_Randomized)
    ->Unit(benchmark::kMillisecond)
    ->Repetitions(5)
    ->ReportAggregatesOnly(true);

BENCHMARK(BM_Simplification_Tipsify)
    ->Unit(benchmark::kMillisecond)
    ->Repetitions(5)
    ->ReportAggregatesOnly(true);


// -----------------------------------------------------------------------------
// 4. Main Function - Exporting Meshes & Running Benchmarks
// -----------------------------------------------------------------------------
int main(int argc, char** argv) {
    std::string filename = "deerhead.obj";
    std::cout << "--- Loading " << filename << " ---" << std::endl;
    
    std::vector<Point_3> vertices;
    std::vector<int> indices;
    if (!load_obj_mesh(filename, vertices, indices)) {
        std::cerr << "ERROR: Make sure '" << filename << "' is in your current directory!" << std::endl;
        return 1;
    } 

    std::cout << "Successfully loaded mesh with " << vertices.size() << " vertices and " 
              << (indices.size() / 3) << " triangles." << std::endl;

    // 1. Prepare the Randomized Layout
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

    // 2. Prepare the Tipsify Layout
    std::vector<int> optimized_indices = TipsifyOptimizer::optimize(randomized_indices, vertices.size(), 24);

    std::cout << "\n--- Exporting 3D Meshes for Visual Comparison ---" << std::endl;
    SMS::Edge_count_ratio_stop_predicate<Surface_mesh> stop(0.5);

    // Build, Decimate, and Export Randomized Result
    Surface_mesh rand_mesh = rebuild_cgal_mesh(vertices, randomized_indices);
    SMS::edge_collapse(rand_mesh, stop);
    CGAL::IO::write_polygon_mesh("deer_result_random.obj", rand_mesh);
    std::cout << "Saved: deer_result_random.obj" << std::endl;

    // Build, Decimate, and Export Tipsify Result
    Surface_mesh tips_mesh = rebuild_cgal_mesh(vertices, optimized_indices);
    SMS::edge_collapse(tips_mesh, stop);
    CGAL::IO::write_polygon_mesh("deer_result_tipsify.obj", tips_mesh);
    std::cout << "Saved: deer_result_tipsify.obj\n" << std::endl;

    std::cout << "--- Starting Google Benchmark (5-Run Average) ---" << std::endl;
    ::benchmark::Initialize(&argc, argv);
    if (::benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;
    ::benchmark::RunSpecifiedBenchmarks();
    ::benchmark::Shutdown();
    return 0;
}