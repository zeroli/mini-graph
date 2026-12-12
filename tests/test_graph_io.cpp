#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/graph_io.hpp>

#include <sstream>
#include <string>

using namespace mini_graph;

namespace {
struct City {
  std::string name;
};
struct Road {
  int km = 0;
};
}  // namespace

TEST(GraphIO, GraphvizDirectedWithLabels) {
  adjacency_list<directedS, City, Road> g;
  auto a = add_vertex(City{"A"}, g);
  auto b = add_vertex(City{"B"}, g);
  add_edge(a, b, Road{7}, g);
  std::ostringstream os;
  write_graphviz(os, g, make_label_writer(get(&City::name, g)), make_label_writer(get(&Road::km, g)));
  EXPECT_EQ(os.str(), std::string("digraph G {\n"
                                  "  0 [label=\"A\"];\n"
                                  "  1 [label=\"B\"];\n"
                                  "  0 -> 1 [label=\"7\"];\n"
                                  "}\n"));
}

TEST(GraphIO, GraphvizUndirectedPlain) {
  adjacency_list<undirectedS> g(2);
  add_edge(0, 1, g);
  std::ostringstream os;
  write_graphviz(os, g);
  EXPECT_EQ(os.str(), std::string("graph G {\n  0;\n  1;\n  0 -- 1;\n}\n"));
}

TEST(GraphIO, EdgeListRoundTrip) {
  adjacency_list<directedS, no_property, Road> g(4);
  add_edge(0, 1, Road{3}, g);
  add_edge(1, 2, Road{5}, g);
  add_edge(3, 0, Road{1}, g);
  std::stringstream ss;
  write_edge_list(ss, g, get(&Road::km, g));
  auto d = read_edge_list<int>(ss, true);
  EXPECT_EQ(d.n, 4u);
  EXPECT_EQ(d.edges.size(), 3u);
  adjacency_list<directedS, no_property, Road> h(d.n);
  for (std::size_t i = 0; i < d.edges.size(); ++i)
    add_edge(d.edges[i].first, d.edges[i].second, Road{d.weights[i]}, h);
  std::ostringstream a, b;
  write_edge_list(a, g, get(&Road::km, g));
  write_edge_list(b, h, get(&Road::km, h));
  EXPECT_EQ(a.str(), b.str());
}

TEST(GraphIO, EdgeListErrors) {
  std::istringstream bad1("x");
  EXPECT_THROW(read_edge_list(bad1));
  std::istringstream bad2("2 1\n0 5\n");
  EXPECT_THROW(read_edge_list(bad2));
  std::istringstream bad3("2 2\n0 1\n");
  EXPECT_THROW(read_edge_list(bad3));
  std::istringstream bad4("2 1\n0 1\n");
  EXPECT_THROW(read_edge_list(bad4, true));
}
