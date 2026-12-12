#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/bellman_ford_shortest_paths.hpp>

#include <limits>

using namespace mini_graph;

namespace {
struct W {
  int w;
};
using DG = adjacency_list<directedS, no_property, W>;
}  // namespace

TEST(BellmanFord, NegativeEdgesNoCycle) {
  DG g(5);
  add_edge(0, 1, W{6}, g);
  add_edge(0, 3, W{7}, g);
  add_edge(1, 2, W{5}, g);
  add_edge(1, 3, W{8}, g);
  add_edge(1, 4, W{-4}, g);
  add_edge(2, 1, W{-2}, g);
  add_edge(3, 2, W{-3}, g);
  add_edge(3, 4, W{9}, g);
  add_edge(4, 0, W{2}, g);
  add_edge(4, 2, W{7}, g);
  auto d = make_vertex_vector_map<int>(g);
  auto p = make_vertex_vector_map<std::size_t>(g);
  EXPECT_TRUE(bellman_ford_shortest_paths(g, 0, get(&W::w, g), p, d));
  int expect[] = {0, 2, 4, 7, -2};  // CLRS 24.4
  for (std::size_t v = 0; v < 5; ++v) EXPECT_EQ(get(d, v), expect[v]);
  EXPECT_EQ(get(p, 1), 2u);
}

TEST(BellmanFord, DetectsNegativeCycle) {
  DG g(3);
  add_edge(0, 1, W{1}, g);
  add_edge(1, 2, W{-1}, g);
  add_edge(2, 1, W{-1}, g);
  auto d = make_vertex_vector_map<int>(g);
  auto p = make_vertex_vector_map<std::size_t>(g);
  EXPECT_FALSE(bellman_ford_shortest_paths(g, 0, get(&W::w, g), p, d));
}

TEST(BellmanFord, UnreachableNegativeCycleIgnored) {
  DG g(4);
  add_edge(0, 1, W{3}, g);
  add_edge(2, 3, W{-5}, g);
  add_edge(3, 2, W{1}, g);
  auto d = make_vertex_vector_map<int>(g);
  auto p = make_vertex_vector_map<std::size_t>(g);
  EXPECT_TRUE(bellman_ford_shortest_paths(g, 0, get(&W::w, g), p, d));
  EXPECT_EQ(get(d, 2), std::numeric_limits<int>::max());
}

TEST(DagShortestPaths, NegativeWeights) {
  DG g(6);
  add_edge(0, 1, W{5}, g);
  add_edge(0, 2, W{3}, g);
  add_edge(1, 2, W{2}, g);
  add_edge(1, 3, W{6}, g);
  add_edge(2, 3, W{7}, g);
  add_edge(2, 4, W{4}, g);
  add_edge(2, 5, W{2}, g);
  add_edge(3, 4, W{-1}, g);
  add_edge(3, 5, W{1}, g);
  add_edge(4, 5, W{-2}, g);
  auto d = make_vertex_vector_map<double>(g);
  auto p = make_vertex_vector_map<std::size_t>(g);
  dag_shortest_paths(g, 1, get(&W::w, g), p, d);
  EXPECT_EQ(get(d, 0), std::numeric_limits<double>::infinity());
  EXPECT_EQ(get(d, 2), 2.0);
  EXPECT_EQ(get(d, 3), 6.0);
  EXPECT_EQ(get(d, 4), 5.0);
  EXPECT_EQ(get(d, 5), 3.0);
  EXPECT_EQ(get(p, 5), 4u);
}
