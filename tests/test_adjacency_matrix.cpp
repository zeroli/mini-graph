#include "mini_test.h"

#include <mini_graph/adjacency_matrix.hpp>
#include <mini_graph/breadth_first_search.hpp>
#include <mini_graph/connected_components.hpp>
#include <mini_graph/dijkstra_shortest_paths.hpp>
#include <mini_graph/minimum_spanning_tree.hpp>

#include <set>
#include <vector>

using namespace mini_graph;

namespace {
struct Len {
  int w = 0;
};
}  // namespace

TEST(AdjacencyMatrix, DirectedBasics) {
  adjacency_matrix<directedS> g(4);
  EXPECT_TRUE(add_edge(0, 1, g).second);
  EXPECT_FALSE(add_edge(0, 1, g).second);  // 不允许平行边
  add_edge(2, 1, g);
  add_edge(1, 3, g);
  EXPECT_EQ(num_edges(g), 3u);
  EXPECT_TRUE(edge(0, 1, g).second);
  EXPECT_FALSE(edge(1, 0, g).second);
  EXPECT_EQ(out_degree(1, g), 1u);
  EXPECT_EQ(in_degree(1, g), 2u);
  std::set<std::size_t> srcs;
  for (auto e : make_range(in_edges(1, g))) srcs.insert(source(e, g));
  EXPECT_TRUE(srcs == (std::set<std::size_t>{0, 2}));
  static_assert(is_bidirectional_v<adjacency_matrix<directedS>>, "");
  remove_edge(0, 1, g);
  EXPECT_EQ(num_edges(g), 2u);
  clear_vertex(1, g);
  EXPECT_EQ(num_edges(g), 0u);
}

TEST(AdjacencyMatrix, UndirectedSymmetric) {
  adjacency_matrix<undirectedS, no_property, Len> g(3);
  auto e = add_edge(2, 0, Len{5}, g).first;
  EXPECT_FALSE(add_edge(0, 2, g).second);  // 同一条无向边
  EXPECT_EQ(g[edge(0, 2, g).first].w, 5);
  EXPECT_EQ(edge(0, 2, g).first, e);
  EXPECT_EQ(out_degree(0, g), 1u);
  EXPECT_EQ(out_degree(2, g), 1u);
  for (auto oe : make_range(out_edges(0, g))) {
    EXPECT_EQ(source(oe, g), 0u);
    EXPECT_EQ(target(oe, g), 2u);
  }
  std::size_t cnt = 0;
  for (auto x : make_range(edges(g))) { (void)x; ++cnt; }
  EXPECT_EQ(cnt, 1u);
}

// 同一套算法在矩阵上直接可用
TEST(AdjacencyMatrix, AlgorithmsRunUnchanged) {
  using G = adjacency_matrix<undirectedS, no_property, Len>;
  G g(5);
  add_edge(0, 1, Len{4}, g);
  add_edge(0, 2, Len{1}, g);
  add_edge(2, 1, Len{2}, g);
  add_edge(1, 3, Len{5}, g);

  auto dist = make_vertex_vector_map<int>(g);
  auto pred = make_vertex_vector_map<std::size_t>(g);
  dijkstra_shortest_paths(g, 0, pred, dist, get(&Len::w, g));
  EXPECT_EQ(get(dist, 1), 3);
  EXPECT_EQ(get(dist, 3), 8);

  auto comp = make_vertex_vector_map<std::size_t>(g);
  EXPECT_EQ(connected_components(g, comp), 2u);

  std::vector<G::edge_descriptor> tree;
  kruskal_minimum_spanning_tree(g, std::back_inserter(tree), get(&Len::w, g));
  int total = 0;
  for (auto& e : tree) total += g[e].w;
  EXPECT_EQ(total, 8);

  auto bd = make_vertex_vector_map<int>(g, 0);
  breadth_first_search(g, 0, make_bfs_visitor(record_distances(bd, on_tree_edge{})));
  EXPECT_EQ(get(bd, 3), 2);
}
