#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/breadth_first_search.hpp>
#include <mini_graph/connected_components.hpp>
#include <mini_graph/dijkstra_shortest_paths.hpp>
#include <mini_graph/graph_adaptors.hpp>

#include <iterator>
#include <set>
#include <vector>

using namespace mini_graph;

namespace {
struct Cap {
  int w = 0;
};
using BG = adjacency_list<bidirectionalS, no_property, Cap>;

template <class Graph>
std::set<std::size_t> reachable(const Graph& g, std::size_t s) {
  std::set<std::size_t> out;
  breadth_first_search(
      g, s, make_bfs_visitor(on_event<on_discover_vertex>([&](std::size_t v, const auto&) { out.insert(v); })));
  return out;
}
}  // namespace

TEST(ReverseGraph, SwapsDirection) {
  BG g(4);
  add_edge(0, 1, Cap{1}, g);
  add_edge(1, 2, Cap{2}, g);
  add_edge(3, 2, Cap{3}, g);
  auto rg = make_reverse_graph(g);
  EXPECT_EQ(num_vertices(rg), 4u);
  EXPECT_EQ(out_degree(2, rg), 2u);
  EXPECT_EQ(in_degree(2, rg), 0u);
  for (auto e : make_range(out_edges(2, rg))) EXPECT_EQ(source(e, rg), 2u);
  EXPECT_TRUE(edge(2, 1, rg).second);
  EXPECT_FALSE(edge(1, 2, rg).second);
  EXPECT_EQ(rg[edge(2, 3, rg).first].w, 3);  // 属性按 id 访问
  // 在反向图上 BFS = 求“哪些点能到达 2”
  EXPECT_TRUE(reachable(rg, 2) == (std::set<std::size_t>{0, 1, 2, 3}));
  EXPECT_TRUE(reachable(g, 2) == (std::set<std::size_t>{2}));
}

TEST(ReverseGraph, BundleMapAndDijkstra) {
  BG g(3);
  add_edge(0, 1, Cap{4}, g);
  add_edge(1, 2, Cap{1}, g);
  add_edge(0, 2, Cap{9}, g);
  auto rg = make_reverse_graph(g);
  auto dist = make_vertex_vector_map<int>(rg);
  auto pred = make_vertex_vector_map<std::size_t>(rg);
  dijkstra_shortest_paths(rg, 2, pred, dist, get(&Cap::w, g));
  EXPECT_EQ(get(dist, 0), 5);  // 反向图中 2 -> 1 -> 0
  EXPECT_EQ(get(pred, 0), 1u);
}

TEST(FilteredGraph, EdgePredicate) {
  BG g(4);
  add_edge(0, 1, Cap{5}, g);
  add_edge(1, 2, Cap{0}, g);  // 被过滤
  add_edge(0, 3, Cap{1}, g);
  auto positive = [&g](const BG::edge_descriptor& e) { return g[e].w > 0; };
  filtered_graph<BG, decltype(positive)> fg(g, positive);
  EXPECT_EQ(out_degree(1, fg), 0u);
  EXPECT_FALSE(edge(1, 2, fg).second);
  EXPECT_EQ(in_degree(2, fg), 0u);
  std::size_t cnt = 0;
  for (auto e : make_range(edges(fg))) { (void)e; ++cnt; }
  EXPECT_EQ(cnt, 2u);
  EXPECT_EQ(num_vertices(fg), 4u);  // 与底层一致
  EXPECT_TRUE(reachable(fg, 0) == (std::set<std::size_t>{0, 1, 3}));
}

TEST(FilteredGraph, VertexPredicateDropsIncidentEdges) {
  adjacency_list<undirectedS> g(5);
  add_edge(0, 1, g);
  add_edge(1, 2, g);
  add_edge(2, 3, g);
  add_edge(3, 4, g);
  auto not2 = [](std::size_t v) { return v != 2; };
  filtered_graph<adjacency_list<undirectedS>, keep_all, decltype(not2)> fg(g, keep_all{}, not2);
  std::vector<std::size_t> vs;
  for (auto v : make_range(vertices(fg))) vs.push_back(v);
  EXPECT_TRUE(vs == (std::vector<std::size_t>{0, 1, 3, 4}));
  EXPECT_EQ(out_degree(1, fg), 1u);
  auto comp = make_vertex_vector_map<std::size_t>(fg);
  EXPECT_EQ(connected_components(fg, comp), 2u);  // 删去割点 2
  EXPECT_NE(get(comp, 0), get(comp, 4));
}

TEST(Adaptors, Compose) {
  BG g(3);
  add_edge(0, 1, Cap{1}, g);
  add_edge(1, 2, Cap{0}, g);
  auto rg = make_reverse_graph(g);
  auto positive = [&g](const BG::edge_descriptor& e) { return g[e].w > 0; };
  filtered_graph<decltype(rg), decltype(positive)> frg(rg, positive);
  EXPECT_TRUE(reachable(frg, 2) == (std::set<std::size_t>{2}));
  EXPECT_TRUE(reachable(frg, 1) == (std::set<std::size_t>{0, 1}));
}
