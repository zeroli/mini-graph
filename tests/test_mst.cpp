#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/minimum_spanning_tree.hpp>

#include <iterator>
#include <random>
#include <vector>

using namespace mini_graph;

namespace {
struct Cost {
  int w;
};
using UG = adjacency_list<undirectedS, no_property, Cost>;

UG clrs_graph() {
  // CLRS 23.1 示例，MST 总权重 37
  UG g(9);
  int es[][3] = {{0, 1, 4}, {0, 7, 8}, {1, 2, 8}, {1, 7, 11}, {2, 3, 7}, {2, 8, 2}, {2, 5, 4},
                 {3, 4, 9}, {3, 5, 14}, {4, 5, 10}, {5, 6, 2}, {6, 7, 1}, {6, 8, 6}, {7, 8, 7}};
  for (auto& e : es) add_edge(e[0], e[1], Cost{e[2]}, g);
  return g;
}

int prim_total(const UG& g, std::size_t root) {
  auto pred = make_vertex_vector_map<std::size_t>(g);
  auto dist = make_vertex_vector_map<int>(g);
  prim_minimum_spanning_tree(g, root, pred, dist, get(&Cost::w, g));
  int total = 0;
  for (std::size_t v = 0; v < num_vertices(g); ++v)
    if (get(pred, v) != v) total += get(dist, v);
  return total;
}
}  // namespace

TEST(DisjointSets, UnionFind) {
  disjoint_sets_with_storage ds(6);
  EXPECT_EQ(ds.count_sets(), 6u);
  EXPECT_TRUE(ds.union_set(0, 1));
  EXPECT_TRUE(ds.union_set(2, 3));
  EXPECT_TRUE(ds.union_set(1, 3));
  EXPECT_FALSE(ds.union_set(0, 2));  // 已在同一集合
  EXPECT_EQ(ds.find_set(0), ds.find_set(3));
  EXPECT_NE(ds.find_set(0), ds.find_set(4));
  EXPECT_EQ(ds.count_sets(), 3u);
}

TEST(Kruskal, ClrsExample) {
  UG g = clrs_graph();
  std::vector<UG::edge_descriptor> tree;
  kruskal_minimum_spanning_tree(g, std::back_inserter(tree), get(&Cost::w, g));
  EXPECT_EQ(tree.size(), 8u);
  int total = 0;
  for (auto& e : tree) total += g[e].w;
  EXPECT_EQ(total, 37);
}

TEST(Prim, ClrsExample) {
  UG g = clrs_graph();
  EXPECT_EQ(prim_total(g, 0), 37);
  EXPECT_EQ(prim_total(g, 4), 37);
}

TEST(Prim, NegativeWeightsAllowed) {
  UG g(3);
  add_edge(0, 1, Cost{-5}, g);
  add_edge(1, 2, Cost{3}, g);
  add_edge(0, 2, Cost{1}, g);
  EXPECT_EQ(prim_total(g, 0), -4);
}

TEST(Prim, SelfLoopIgnored) {
  UG g(2);
  add_edge(0, 0, Cost{-9}, g);
  add_edge(0, 1, Cost{2}, g);
  EXPECT_EQ(prim_total(g, 0), 2);
}

TEST(MST, KruskalMatchesPrimOnRandomGraphs) {
  std::mt19937 rng(3);
  for (int round = 0; round < 20; ++round) {
    const int n = 30;
    UG g(n);
    for (int i = 1; i < n; ++i) add_edge(i, rng() % i, Cost{int(rng() % 50)}, g);  // 保证连通
    for (int k = 0; k < 60; ++k) add_edge(rng() % n, rng() % n, Cost{int(rng() % 50)}, g);
    std::vector<UG::edge_descriptor> tree;
    kruskal_minimum_spanning_tree(g, std::back_inserter(tree), get(&Cost::w, g));
    int k_total = 0;
    for (auto& e : tree) k_total += g[e].w;
    EXPECT_EQ(tree.size(), std::size_t(n - 1));
    EXPECT_EQ(prim_total(g, 0), k_total);
  }
}

TEST(Kruskal, Forest) {
  UG g(4);
  add_edge(0, 1, Cost{1}, g);
  add_edge(2, 3, Cost{1}, g);
  std::vector<UG::edge_descriptor> tree;
  kruskal_minimum_spanning_tree(g, std::back_inserter(tree), get(&Cost::w, g));
  EXPECT_EQ(tree.size(), 2u);
}
