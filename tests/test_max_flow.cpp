#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/max_flow.hpp>

#include <functional>
#include <random>
#include <vector>

using namespace mini_graph;

namespace {
using G = adjacency_list<directedS>;
using E = G::edge_descriptor;

struct Net {
  G g;
  vector_property_map<int, edge_id_map<E>> cap;
  vector_property_map<int, edge_id_map<E>> res;
  vector_property_map<E, edge_id_map<E>> rev;
  explicit Net(std::size_t n) : g(n) {}
  E add(std::size_t u, std::size_t v, int c) { return add_flow_edge(u, v, c, g, cap, rev); }
  int run(std::size_t s, std::size_t t) { return edmonds_karp_max_flow(g, s, t, cap, res, rev); }
};
}  // namespace

TEST(MaxFlow, ClrsExample) {
  // CLRS 26.1：最大流 23
  Net n(6);
  n.add(0, 1, 16);
  n.add(0, 2, 13);
  n.add(1, 3, 12);
  n.add(2, 1, 4);
  n.add(2, 4, 14);
  n.add(3, 2, 9);
  n.add(3, 5, 20);
  n.add(4, 3, 7);
  n.add(4, 5, 4);
  EXPECT_EQ(n.run(0, 5), 23);

  // 流量守恒与容量约束
  std::vector<int> net(6, 0);
  for (auto e : make_range(edges(n.g))) {
    int f = get(n.cap, e) - get(n.res, e);
    if (get(n.cap, e) > 0) {
      EXPECT_TRUE(f >= 0 && f <= get(n.cap, e));
      net[source(e, n.g)] -= f;
      net[target(e, n.g)] += f;
    }
  }
  for (int v = 1; v <= 4; ++v) EXPECT_EQ(net[v], 0);
  EXPECT_EQ(net[5], 23);

  // 最小割容量 = 最大流
  auto side = min_cut_source_side(n.g, 0, n.res);
  EXPECT_TRUE(side[0]);
  EXPECT_FALSE(side[5]);
  int cut = 0;
  for (auto e : make_range(edges(n.g)))
    if (side[source(e, n.g)] && !side[target(e, n.g)]) cut += get(n.cap, e);
  EXPECT_EQ(cut, 23);
}

TEST(MaxFlow, DisconnectedIsZero) {
  Net n(3);
  n.add(0, 1, 5);
  EXPECT_EQ(n.run(0, 2), 0);
}

TEST(MaxFlow, NeedsReverseEdgeCancellation) {
  // 若第一条增广路走 0-1-2-3，必须通过反向边 2->1 撤销流量才能得到 2
  Net n(4);
  n.add(0, 1, 1);
  n.add(0, 2, 1);
  n.add(1, 2, 1);
  n.add(1, 3, 1);
  n.add(2, 3, 1);
  EXPECT_EQ(n.run(0, 3), 2);
}

// 二分图最大匹配：随机对拍匈牙利算法
TEST(MaxFlow, BipartiteMatchingMatchesKuhn) {
  std::mt19937 rng(5);
  for (int round = 0; round < 10; ++round) {
    const int L = 8, R = 8;
    std::vector<std::vector<int>> adj(L);
    Net n(L + R + 2);
    const std::size_t s = L + R, t = L + R + 1;
    for (int i = 0; i < L; ++i) n.add(s, i, 1);
    for (int j = 0; j < R; ++j) n.add(L + j, t, 1);
    for (int i = 0; i < L; ++i)
      for (int j = 0; j < R; ++j)
        if (rng() % 4 == 0) {
          adj[i].push_back(j);
          n.add(i, L + j, 1);
        }
    std::vector<int> match(R, -1);
    std::vector<char> used;
    std::function<bool(int)> kuhn = [&](int u) {
      for (int v : adj[u]) {
        if (used[v]) continue;
        used[v] = 1;
        if (match[v] < 0 || kuhn(match[v])) {
          match[v] = u;
          return true;
        }
      }
      return false;
    };
    int m = 0;
    for (int i = 0; i < L; ++i) {
      used.assign(R, 0);
      if (kuhn(i)) ++m;
    }
    EXPECT_EQ(n.run(s, t), m);
  }
}
