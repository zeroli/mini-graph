#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/breadth_first_search.hpp>

#include <vector>

using namespace mini_graph;

TEST(BFS, DistancesAndPredecessors) {
  using G = adjacency_list<undirectedS>;
  G g(6);
  add_edge(0, 1, g);
  add_edge(0, 2, g);
  add_edge(1, 3, g);
  add_edge(2, 3, g);
  add_edge(3, 4, g);
  auto dist = make_vertex_vector_map<int>(g, -1);
  auto pred = make_vertex_vector_map<std::size_t>(g, graph_traits<G>::null_vertex());
  put(dist, 0, 0);
  breadth_first_search(g, 0,
                       make_bfs_visitor(record_distances(dist, on_tree_edge{}),
                                        record_predecessors(pred, on_tree_edge{})));
  EXPECT_EQ(get(dist, 3), 2);
  EXPECT_EQ(get(dist, 4), 3);
  EXPECT_EQ(get(dist, 5), -1);  // 不可达
  EXPECT_EQ(get(pred, 4), 3u);
  EXPECT_EQ(get(pred, 1), 0u);
}

TEST(BFS, DiscoverOrderAndEvents) {
  adjacency_list<directedS> g(4);
  add_edge(0, 1, g);
  add_edge(0, 2, g);
  add_edge(1, 2, g);
  add_edge(2, 3, g);
  std::vector<std::size_t> order;
  int non_tree = 0, gray = 0, finished = 0;
  breadth_first_search(
      g, 0,
      make_bfs_visitor(
          on_event<on_discover_vertex>([&](std::size_t v, const auto&) { order.push_back(v); }),
          on_event<on_non_tree_edge>([&](const auto&, const auto&) { ++non_tree; }),
          on_event<on_gray_target>([&](const auto&, const auto&) { ++gray; }),
          on_event<on_finish_vertex>([&](std::size_t, const auto&) { ++finished; })));
  EXPECT_TRUE(order == (std::vector<std::size_t>{0, 1, 2, 3}));
  EXPECT_EQ(non_tree, 1);  // 检查 1->2 时 2 仍在队列中（灰色）
  EXPECT_EQ(gray, 1);
  EXPECT_EQ(finished, 4);
}

// 继承方式定制访问者
struct CountingVisitor : default_bfs_visitor {
  int* examined;
  explicit CountingVisitor(int* p) : examined(p) {}
  template <class E, class G>
  void examine_edge(E, G&) { ++*examined; }
};

TEST(BFS, InheritedVisitorAndMultiSource) {
  adjacency_list<directedS> g(4);
  add_edge(0, 1, g);
  add_edge(2, 3, g);
  int n = 0;
  breadth_first_search(g, 0, CountingVisitor(&n));
  EXPECT_EQ(n, 1);

  auto color = make_vertex_vector_map<default_color_type>(g);
  std::vector<std::size_t> srcs{0, 2};
  fifo_queue<std::size_t> q;
  default_bfs_visitor vis;
  breadth_first_visit(g, srcs.begin(), srcs.end(), q, vis, color);
  for (std::size_t v = 0; v < 4; ++v) EXPECT_TRUE(get(color, v) == default_color_type::black);
}
