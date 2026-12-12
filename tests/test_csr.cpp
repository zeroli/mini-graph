#include "mini_test.h"

#include <mini_graph/compressed_sparse_row_graph.hpp>
#include <mini_graph/connected_components.hpp>
#include <mini_graph/dijkstra_shortest_paths.hpp>

#include <utility>
#include <vector>

using namespace mini_graph;

namespace {
struct Wt {
  int w = 0;
};
}  // namespace

TEST(CSR, LayoutFromUnsortedEdges) {
  std::vector<std::pair<int, int>> es{{2, 0}, {0, 1}, {2, 1}, {0, 2}, {3, 3}};
  compressed_sparse_row_graph<> g(edges_are_unsorted, es.begin(), es.end(), 5);
  EXPECT_EQ(num_vertices(g), 5u);
  EXPECT_EQ(num_edges(g), 5u);
  EXPECT_TRUE(g.m_rowstart == (std::vector<std::size_t>{0, 2, 2, 4, 5, 5}));
  // 计数排序是稳定的：同一源点的边保持输入顺序
  EXPECT_TRUE(g.m_column == (std::vector<std::size_t>{1, 2, 0, 1, 3}));
  EXPECT_EQ(out_degree(1, g), 0u);
  EXPECT_EQ(out_degree(2, g), 2u);
  EXPECT_TRUE(edge(2, 1, g).second);
  EXPECT_FALSE(edge(1, 2, g).second);

  std::vector<std::pair<std::size_t, std::size_t>> seen;
  for (auto e : make_range(edges(g))) seen.emplace_back(source(e, g), target(e, g));
  std::vector<std::pair<std::size_t, std::size_t>> expect{{0, 1}, {0, 2}, {2, 0}, {2, 1}, {3, 3}};
  EXPECT_TRUE(seen == expect);
}

TEST(CSR, EdgePropertiesFollowTheirEdges) {
  std::vector<std::pair<int, int>> es{{1, 0}, {0, 1}};
  std::vector<Wt> ws{{10}, {20}};
  compressed_sparse_row_graph<no_property, Wt> g(edges_are_unsorted, es.begin(), es.end(),
                                                 ws.begin(), 2);
  EXPECT_EQ(g[edge(1, 0, g).first].w, 10);
  EXPECT_EQ(g[edge(0, 1, g).first].w, 20);
}

TEST(CSR, AlgorithmsRunUnchanged) {
  std::vector<std::pair<int, int>> es{{0, 1}, {1, 2}, {0, 2}, {2, 0}, {3, 4}};
  std::vector<Wt> ws{{1}, {1}, {5}, {1}, {1}};
  using G = compressed_sparse_row_graph<no_property, Wt>;
  G g(edges_are_unsorted, es.begin(), es.end(), ws.begin(), 5);
  auto dist = make_vertex_vector_map<int>(g);
  auto pred = make_vertex_vector_map<std::size_t>(g);
  dijkstra_shortest_paths(g, 0, pred, dist, get(&Wt::w, g));
  EXPECT_EQ(get(dist, 2), 2);
  EXPECT_EQ(get(pred, 2), 1u);

  auto comp = make_vertex_vector_map<std::size_t>(g);
  EXPECT_EQ(strong_components(g, comp), 3u);  // {0,1,2} {3} {4}
}
