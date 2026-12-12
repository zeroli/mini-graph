#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/connected_components.hpp>

#include <random>
#include <vector>

using namespace mini_graph;

TEST(ConnectedComponents, CountsAndLabels) {
  adjacency_list<undirectedS> g(7);
  add_edge(0, 1, g);
  add_edge(1, 2, g);
  add_edge(3, 4, g);
  add_edge(5, 5, g);  // 自环
  auto comp = make_vertex_vector_map<std::size_t>(g);
  EXPECT_EQ(connected_components(g, comp), 4u);  // {0,1,2} {3,4} {5} {6}
  EXPECT_EQ(get(comp, 0), get(comp, 2));
  EXPECT_EQ(get(comp, 3), get(comp, 4));
  EXPECT_NE(get(comp, 0), get(comp, 3));
  EXPECT_NE(get(comp, 5), get(comp, 6));
  EXPECT_EQ(get(comp, 6), 3u);
}

TEST(StrongComponents, ClrsExample) {
  // CLRS 22.5：a..h = 0..7，SCC 为 {a,b,e} {c,d} {f,g} {h}
  adjacency_list<directedS> g(8);
  int es[][2] = {{0, 1}, {1, 2}, {1, 4}, {1, 5}, {2, 3}, {2, 6}, {3, 2}, {3, 7},
                 {4, 0}, {4, 5}, {5, 6}, {6, 5}, {6, 7}, {7, 7}};
  for (auto& e : es) add_edge(e[0], e[1], g);
  auto comp = make_vertex_vector_map<std::size_t>(g);
  EXPECT_EQ(strong_components(g, comp), 4u);
  EXPECT_TRUE(get(comp, 0) == get(comp, 1) && get(comp, 1) == get(comp, 4));
  EXPECT_EQ(get(comp, 2), get(comp, 3));
  EXPECT_EQ(get(comp, 5), get(comp, 6));
  EXPECT_NE(get(comp, 0), get(comp, 2));
  EXPECT_NE(get(comp, 2), get(comp, 5));
  // 逆拓扑序编号：汇点分量 {h} 最先完成
  EXPECT_EQ(get(comp, 7), 0u);
}

TEST(StrongComponents, DagHasSingletonComponents) {
  adjacency_list<directedS> g(4);
  add_edge(0, 1, g);
  add_edge(1, 2, g);
  add_edge(0, 3, g);
  auto comp = make_vertex_vector_map<std::size_t>(g);
  EXPECT_EQ(strong_components(g, comp), 4u);
}

// 与“传递闭包互达”暴力解对拍
TEST(StrongComponents, RandomMatchesReachability) {
  std::mt19937 rng(11);
  for (int round = 0; round < 10; ++round) {
    const int n = 25;
    adjacency_list<directedS> g(n);
    std::vector<std::vector<char>> r(n, std::vector<char>(n, 0));
    for (int i = 0; i < n; ++i) r[i][i] = 1;
    for (int k = 0; k < 45; ++k) {
      int u = rng() % n, v = rng() % n;
      add_edge(u, v, g);
      r[u][v] = 1;
    }
    for (int k = 0; k < n; ++k)
      for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
          if (r[i][k] && r[k][j]) r[i][j] = 1;
    auto comp = make_vertex_vector_map<std::size_t>(g);
    strong_components(g, comp);
    for (int i = 0; i < n; ++i)
      for (int j = 0; j < n; ++j)
        EXPECT_EQ(get(comp, i) == get(comp, j), r[i][j] && r[j][i]);
  }
}
