#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/dijkstra_shortest_paths.hpp>

#include <algorithm>
#include <limits>
#include <random>
#include <vector>

using namespace mini_graph;

TEST(DAryHeap, DecreaseKeyAndOrdering) {
  std::vector<int> pri{50, 40, 30, 20, 10, 60};
  auto dist = make_iterator_property_map(pri.begin(), identity_property_map());
  vector_property_map<std::size_t> idx(pri.size(), std::size_t(-1));
  d_ary_heap_indirect<std::size_t, 3, decltype(idx), decltype(dist)> h(dist, idx);
  for (std::size_t i = 0; i < pri.size(); ++i) h.push(i);
  EXPECT_EQ(h.top(), 4u);
  pri[5] = 1;  // decrease-key
  h.update(5);
  EXPECT_EQ(h.top(), 5u);
  std::vector<std::size_t> out;
  while (!h.empty()) {
    out.push_back(h.top());
    h.pop();
  }
  EXPECT_TRUE(out == (std::vector<std::size_t>{5, 4, 3, 2, 1, 0}));
  EXPECT_FALSE(h.contains(0));
}

TEST(DAryHeap, RandomizedMatchesSort) {
  std::mt19937 rng(42);
  std::vector<int> pri(500);
  for (auto& p : pri) p = int(rng() % 10000);
  auto dist = make_iterator_property_map(pri.begin(), identity_property_map());
  vector_property_map<std::size_t> idx(pri.size(), std::size_t(-1));
  d_ary_heap_indirect<std::size_t, 4, decltype(idx), decltype(dist)> h(dist, idx);
  for (std::size_t i = 0; i < pri.size(); ++i) h.push(i);
  for (int k = 0; k < 200; ++k) {
    std::size_t v = rng() % pri.size();
    pri[v] -= int(rng() % 500);
    h.update(v);
  }
  std::vector<int> got;
  while (!h.empty()) {
    got.push_back(pri[h.top()]);
    h.pop();
  }
  EXPECT_TRUE(std::is_sorted(got.begin(), got.end()));
  EXPECT_EQ(got.size(), pri.size());
}

namespace {
struct Road {
  int w;
};
using G = adjacency_list<directedS, no_property, Road>;

G sample() {
  // 经典 CLRS 示例
  G g(5);
  add_edge(0, 1, Road{10}, g);
  add_edge(0, 3, Road{5}, g);
  add_edge(1, 2, Road{1}, g);
  add_edge(1, 3, Road{2}, g);
  add_edge(2, 4, Road{4}, g);
  add_edge(3, 1, Road{3}, g);
  add_edge(3, 2, Road{9}, g);
  add_edge(3, 4, Road{2}, g);
  add_edge(4, 0, Road{7}, g);
  add_edge(4, 2, Road{6}, g);
  return g;
}
}  // namespace

TEST(Dijkstra, ClrsExample) {
  G g = sample();
  auto dist = make_vertex_vector_map<int>(g);
  auto pred = make_vertex_vector_map<std::size_t>(g);
  dijkstra_shortest_paths(g, 0, pred, dist, get(&Road::w, g));
  std::vector<int> expect{0, 8, 9, 5, 7};
  for (std::size_t v = 0; v < 5; ++v) EXPECT_EQ(get(dist, v), expect[v]);
  EXPECT_EQ(get(pred, 2), 1u);
  EXPECT_EQ(get(pred, 1), 3u);
  EXPECT_EQ(get(pred, 0), 0u);
}

TEST(Dijkstra, UnreachableIsInfinityAndVisitorEvents) {
  adjacency_list<undirectedS> g(4);
  add_edge(0, 1, g);
  add_edge(1, 2, g);
  auto dist = make_vertex_vector_map<double>(g);
  auto pred = make_vertex_vector_map<std::size_t>(g);
  int relaxed = 0;
  std::vector<std::size_t> order;
  dijkstra_shortest_paths(
      g, 0, pred, dist, make_constant_property_map<adjacency_list<undirectedS>::edge_descriptor>(1.0),
      make_dijkstra_visitor(
          on_event<on_edge_relaxed>([&](const auto&, const auto&) { ++relaxed; }),
          on_event<on_examine_vertex>([&](std::size_t v, const auto&) { order.push_back(v); })));
  EXPECT_EQ(get(dist, 2), 2.0);
  EXPECT_EQ(get(dist, 3), std::numeric_limits<double>::infinity());
  EXPECT_EQ(relaxed, 2);
  EXPECT_TRUE(order == (std::vector<std::size_t>{0, 1, 2}));
}

TEST(Dijkstra, NegativeWeightThrows) {
  G g(2);
  add_edge(0, 1, Road{-1}, g);
  auto dist = make_vertex_vector_map<int>(g);
  auto pred = make_vertex_vector_map<std::size_t>(g);
  EXPECT_THROW_MSG(dijkstra_shortest_paths(g, 0, pred, dist, get(&Road::w, g)), "negative");
}

// 与 Floyd-Warshall 暴力结果对拍
TEST(Dijkstra, RandomGraphMatchesFloyd) {
  std::mt19937 rng(7);
  const int n = 40;
  G g(n);
  const int INF = std::numeric_limits<int>::max() / 4;
  std::vector<std::vector<int>> fw(n, std::vector<int>(n, INF));
  for (int i = 0; i < n; ++i) fw[i][i] = 0;
  for (int k = 0; k < 200; ++k) {
    int u = rng() % n, v = rng() % n, w = rng() % 100;
    add_edge(u, v, Road{w}, g);
    fw[u][v] = std::min(fw[u][v], w);
  }
  for (int k = 0; k < n; ++k)
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j) fw[i][j] = std::min(fw[i][j], fw[i][k] + fw[k][j]);
  auto dist = make_vertex_vector_map<int>(g);
  auto pred = make_vertex_vector_map<std::size_t>(g);
  dijkstra_shortest_paths(g, 0, pred, dist, get(&Road::w, g));
  for (int v = 0; v < n; ++v) {
    int d = get(dist, v);
    if (fw[0][v] >= INF) EXPECT_EQ(d, std::numeric_limits<int>::max());
    else EXPECT_EQ(d, fw[0][v]);
  }
}
