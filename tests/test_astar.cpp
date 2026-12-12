#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/astar_search.hpp>
#include <mini_graph/dijkstra_shortest_paths.hpp>

#include <cstdlib>
#include <random>
#include <vector>

using namespace mini_graph;

namespace {
struct Step {
  int w = 1;
};
using G = adjacency_list<undirectedS, no_property, Step>;

// W×H 网格，随机挖掉一些格子（不连边）。
G make_grid(int W, int H, unsigned seed, std::vector<char>& blocked) {
  std::mt19937 rng(seed);
  G g(W * H);
  blocked.assign(W * H, 0);
  for (int i = 0; i < W * H; ++i) blocked[i] = (rng() % 5 == 0);
  blocked[0] = blocked[W * H - 1] = 0;
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      int v = y * W + x;
      if (blocked[v]) continue;
      int wgt = 1 + int(rng() % 3);
      if (x + 1 < W && !blocked[v + 1]) add_edge(v, v + 1, Step{wgt}, g);
      if (y + 1 < H && !blocked[v + W]) add_edge(v, v + W, Step{wgt}, g);
    }
  return g;
}

struct Manhattan {
  int W, goal;
  int operator()(std::size_t v) const {
    int x = int(v) % W, y = int(v) / W;
    return std::abs(x - goal % W) + std::abs(y - goal / W);
  }
};
}  // namespace

TEST(AStar, MatchesDijkstraOnGrids) {
  const int W = 20, H = 20, goal = W * H - 1;
  for (unsigned seed = 1; seed <= 5; ++seed) {
    std::vector<char> blocked;
    G g = make_grid(W, H, seed, blocked);
    auto d1 = make_vertex_vector_map<int>(g);
    auto p1 = make_vertex_vector_map<std::size_t>(g);
    dijkstra_shortest_paths(g, 0, p1, d1, get(&Step::w, g));

    auto d2 = make_vertex_vector_map<int>(g);
    auto p2 = make_vertex_vector_map<std::size_t>(g);
    auto cost = make_vertex_vector_map<int>(g);
    astar_search(g, 0, Manhattan{W, goal}, p2, d2, cost, get(&Step::w, g));
    for (std::size_t v = 0; v < num_vertices(g); ++v) EXPECT_EQ(get(d2, v), get(d1, v));
  }
}

TEST(AStar, EarlyExitExaminesFewerVertices) {
  const int W = 30, H = 30, goal = W * H - 1;
  G g(W * H);
  for (int y = 0; y < H; ++y)
    for (int x = 0; x < W; ++x) {
      int v = y * W + x;
      if (x + 1 < W) add_edge(v, v + 1, Step{1}, g);
      if (y + 1 < H) add_edge(v, v + W, Step{1}, g);
    }
  auto run = [&](auto h) {
    int examined = 0;
    auto d = make_vertex_vector_map<int>(g);
    auto p = make_vertex_vector_map<std::size_t>(g);
    auto c = make_vertex_vector_map<int>(g);
    bool found = astar_search(
        g, 0, h, p, d, c, get(&Step::w, g),
        make_astar_visitor(on_event<on_examine_vertex>([&](std::size_t v, const auto&) {
          ++examined;
          if (int(v) == goal) throw found_goal{};
        })));
    EXPECT_TRUE(found);
    EXPECT_EQ(get(d, goal), (W - 1) + (H - 1));
    return examined;
  };
  int with_h = run(Manhattan{W, goal});
  int without_h = run([](std::size_t) { return 0; });  // h=0 即 Dijkstra
  EXPECT_TRUE(with_h < without_h);
}

TEST(AStar, InconsistentHeuristicStillOptimal) {
  // 0->1 (1), 0->2 (1), 1->3 (1), 2->3 (3), 3->4 (5)
  // h(1)=4 高估使 1 晚出堆，3 先经 2 以代价 4 关闭，随后必须经 1 以代价 2 重新打开。
  adjacency_list<directedS, no_property, Step> g(5);
  add_edge(0, 1, Step{1}, g);
  add_edge(0, 2, Step{1}, g);
  add_edge(1, 3, Step{1}, g);
  add_edge(2, 3, Step{3}, g);
  add_edge(3, 4, Step{5}, g);
  auto h = [](std::size_t v) { return v == 1 ? 4 : 0; };
  auto d = make_vertex_vector_map<int>(g);
  auto p = make_vertex_vector_map<std::size_t>(g);
  auto c = make_vertex_vector_map<int>(g);
  astar_search(g, 0, h, p, d, c, get(&Step::w, g));
  EXPECT_EQ(get(d, 3), 2);
  EXPECT_EQ(get(d, 4), 7);
  EXPECT_EQ(get(p, 3), 1u);
}
