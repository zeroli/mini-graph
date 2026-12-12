#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/depth_first_search.hpp>

#include <algorithm>
#include <iterator>
#include <vector>

using namespace mini_graph;

TEST(DFS, EdgeClassificationDirected) {
  adjacency_list<directedS> g(4);
  add_edge(0, 1, g);  // tree
  add_edge(1, 2, g);  // tree
  add_edge(2, 0, g);  // back
  add_edge(0, 2, g);  // forward
  add_edge(3, 2, g);  // cross
  int tree = 0, back = 0, fc = 0;
  depth_first_search(
      g, make_dfs_visitor(
             on_event<on_tree_edge>([&](const auto&, const auto&) { ++tree; }),
             on_event<on_back_edge>([&](const auto&, const auto&) { ++back; }),
             on_event<on_forward_or_cross_edge>([&](const auto&, const auto&) { ++fc; })));
  EXPECT_EQ(tree, 2);
  EXPECT_EQ(back, 1);
  EXPECT_EQ(fc, 2);
}

TEST(DFS, DiscoverFinishTimesNest) {
  adjacency_list<directedS> g(3);
  add_edge(0, 1, g);
  add_edge(1, 2, g);
  auto d = make_vertex_vector_map<int>(g);
  auto f = make_vertex_vector_map<int>(g);
  int t = 0;
  depth_first_search(g, make_dfs_visitor(stamp_times(d, t, on_discover_vertex{}),
                                         stamp_times(f, t, on_finish_vertex{})));
  // 括号定理：子孙的 [d,f] 区间嵌套在祖先区间内
  EXPECT_TRUE(get(d, 0) < get(d, 1) && get(f, 1) < get(f, 0));
  EXPECT_TRUE(get(d, 1) < get(d, 2) && get(f, 2) < get(f, 1));
  EXPECT_EQ(t, 6);
}

TEST(DFS, StartVertexAndForest) {
  adjacency_list<directedS> g(4);
  add_edge(2, 3, g);
  add_edge(0, 1, g);
  std::vector<std::size_t> starts;
  depth_first_search(
      g,
      make_dfs_visitor(on_event<on_start_vertex>([&](std::size_t v, const auto&) { starts.push_back(v); })),
      make_vertex_vector_map<default_color_type>(g), 2);
  EXPECT_TRUE(starts == (std::vector<std::size_t>{2, 0}));
}

TEST(DFS, UndirectedParentEdgeIsNotBackEdge) {
  adjacency_list<undirectedS> path(3);
  add_edge(0, 1, path);
  add_edge(1, 2, path);
  EXPECT_FALSE(has_cycle(path));

  adjacency_list<undirectedS> tri(3);
  add_edge(0, 1, tri);
  add_edge(1, 2, tri);
  add_edge(2, 0, tri);
  EXPECT_TRUE(has_cycle(tri));

  adjacency_list<undirectedS> par(2);  // 平行边构成环
  add_edge(0, 1, par);
  add_edge(0, 1, par);
  EXPECT_TRUE(has_cycle(par));
}

TEST(TopologicalSort, OrdersDag) {
  adjacency_list<directedS> g(6);
  std::vector<std::pair<int, int>> es{{5, 2}, {5, 0}, {4, 0}, {4, 1}, {2, 3}, {3, 1}};
  for (auto& e : es) add_edge(e.first, e.second, g);
  std::vector<std::size_t> order;
  topological_sort(g, std::back_inserter(order));
  std::reverse(order.begin(), order.end());
  ASSERT_EQ(order.size(), 6u);
  std::vector<std::size_t> pos(6);
  for (std::size_t i = 0; i < order.size(); ++i) pos[order[i]] = i;
  for (auto& e : es) EXPECT_TRUE(pos[e.first] < pos[e.second]);
  EXPECT_FALSE(has_cycle(g));
}

TEST(TopologicalSort, ThrowsOnCycle) {
  adjacency_list<directedS> g(2);
  add_edge(0, 1, g);
  add_edge(1, 0, g);
  std::vector<std::size_t> out;
  EXPECT_THROW_MSG(topological_sort(g, std::back_inserter(out)), "not a DAG");
}

TEST(DFS, DeepChainNoStackOverflow) {
  const std::size_t n = 200000;
  adjacency_list<directedS> g(n);
  for (std::size_t i = 0; i + 1 < n; ++i) add_edge(i, i + 1, g);
  std::vector<std::size_t> order;
  topological_sort(g, std::back_inserter(order));
  EXPECT_EQ(order.front(), n - 1);
}
