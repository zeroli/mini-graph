#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>

#include <set>
#include <string>
#include <vector>

using namespace mini_graph;

TEST(AdjacencyList, DirectedBasics) {
  adjacency_list<directedS> g(3);
  EXPECT_EQ(num_vertices(g), 3u);
  add_edge(0, 1, g);
  add_edge(0, 2, g);
  add_edge(1, 2, g);
  EXPECT_EQ(num_edges(g), 3u);
  EXPECT_EQ(out_degree(0, g), 2u);
  EXPECT_EQ(out_degree(2, g), 0u);
  EXPECT_TRUE(edge(0, 1, g).second);
  EXPECT_FALSE(edge(1, 0, g).second);
  EXPECT_TRUE(is_directed(g));

  std::vector<std::size_t> targets;
  for (auto e : make_range(out_edges(0, g))) {
    EXPECT_EQ(source(e, g), 0u);
    targets.push_back(target(e, g));
  }
  EXPECT_EQ(targets.size(), 2u);
  EXPECT_EQ(targets[0], 1u);
  EXPECT_EQ(targets[1], 2u);
}

TEST(AdjacencyList, AddEdgeGrowsVertexSet) {
  adjacency_list<> g;
  add_edge(2, 5, g);
  EXPECT_EQ(num_vertices(g), 6u);
}

TEST(AdjacencyList, UndirectedEdgeSeenFromBothEnds) {
  adjacency_list<undirectedS> g(3);
  add_edge(0, 1, g);
  add_edge(1, 2, g);
  EXPECT_EQ(num_edges(g), 2u);
  EXPECT_EQ(out_degree(1, g), 2u);
  EXPECT_TRUE(edge(1, 0, g).second);
  EXPECT_EQ(edge(1, 0, g).first, edge(0, 1, g).first);  // 同一条边
  // out_edges(v) 中 source 总是 v
  for (auto e : make_range(out_edges(1, g))) EXPECT_EQ(source(e, g), 1u);
  std::size_t cnt = 0;
  for (auto e : make_range(edges(g))) { (void)e; ++cnt; }
  EXPECT_EQ(cnt, 2u);  // 不重复
  EXPECT_FALSE(is_directed(g));
}

TEST(AdjacencyList, BidirectionalInEdges) {
  adjacency_list<bidirectionalS> g(3);
  add_edge(0, 2, g);
  add_edge(1, 2, g);
  EXPECT_EQ(in_degree(2, g), 2u);
  EXPECT_EQ(degree(2, g), 2u);
  std::set<std::size_t> srcs;
  for (auto e : make_range(in_edges(2, g))) {
    EXPECT_EQ(target(e, g), 2u);
    srcs.insert(source(e, g));
  }
  EXPECT_TRUE(srcs == (std::set<std::size_t>{0, 1}));
}

TEST(AdjacencyList, AdjacentVertices) {
  adjacency_list<> g(4);
  add_edge(0, 3, g);
  add_edge(0, 1, g);
  std::vector<std::size_t> adj;
  for (auto v : make_range(adjacent_vertices(0, g))) adj.push_back(v);
  EXPECT_TRUE(adj == (std::vector<std::size_t>{3, 1}));
}

TEST(AdjacencyList, RemoveEdgeAndClearVertex) {
  adjacency_list<bidirectionalS> g(3);
  add_edge(0, 1, g);
  add_edge(0, 1, g);  // 平行边
  add_edge(1, 2, g);
  add_edge(2, 0, g);
  remove_edge(0, 1, g);
  EXPECT_EQ(num_edges(g), 2u);
  EXPECT_FALSE(edge(0, 1, g).second);
  EXPECT_EQ(in_degree(1, g), 0u);
  clear_vertex(2, g);
  EXPECT_EQ(num_edges(g), 0u);
  EXPECT_EQ(out_degree(1, g), 0u);
  EXPECT_TRUE(edges(g).first == edges(g).second);
}

TEST(AdjacencyList, ClearVertexDirectedFindsIncoming) {
  adjacency_list<directedS> g(3);
  add_edge(0, 2, g);
  add_edge(1, 2, g);
  add_edge(2, 0, g);
  clear_vertex(2, g);
  EXPECT_EQ(num_edges(g), 0u);
  EXPECT_EQ(out_degree(0, g), 0u);
}

TEST(AdjacencyList, UndirectedRemoveEdge) {
  adjacency_list<undirectedS> g(2);
  auto e = add_edge(0, 1, g).first;
  remove_edge(e, g);
  EXPECT_EQ(out_degree(0, g), 0u);
  EXPECT_EQ(out_degree(1, g), 0u);
}

struct City {
  std::string name;
  int population = 0;
};
struct Road {
  double km = 0;
};
struct Map {
  std::string title;
};

TEST(AdjacencyList, BundledProperties) {
  using G = adjacency_list<undirectedS, City, Road, Map>;
  G g;
  auto a = add_vertex(City{"A", 10}, g);
  auto b = add_vertex(City{"B", 20}, g);
  auto e = add_edge(a, b, Road{3.5}, g).first;
  g[graph_bundle].title = "demo";
  EXPECT_EQ(g[a].name, std::string("A"));
  EXPECT_EQ(g[b].population, 20);
  EXPECT_EQ(g[e].km, 3.5);
  g[e].km = 4.0;
  EXPECT_EQ(g[edge(b, a, g).first].km, 4.0);
  EXPECT_EQ(g[graph_bundle].title, std::string("demo"));
}

TEST(AdjacencyList, ConstructFromEdgeRange) {
  std::vector<std::pair<int, int>> es{{0, 1}, {1, 2}, {2, 0}};
  std::vector<Road> ps{{1}, {2}, {3}};
  adjacency_list<directedS, no_property, Road> g(es.begin(), es.end(), ps.begin(), 3);
  EXPECT_EQ(num_edges(g), 3u);
  EXPECT_EQ(g[edge(2, 0, g).first].km, 3.0);
}

TEST(GraphTraits, TypesAndNullVertex) {
  using G = adjacency_list<bidirectionalS>;
  using T = graph_traits<G>;
  static_assert(std::is_same<T::vertex_descriptor, std::size_t>::value, "");
  static_assert(is_directed_v<G> && is_bidirectional_v<G>, "");
  static_assert(!is_directed_v<adjacency_list<undirectedS>>, "");
  EXPECT_NE(T::null_vertex(), 0u);
}
