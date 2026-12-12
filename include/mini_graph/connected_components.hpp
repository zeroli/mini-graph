#pragma once
// 连通分量：
//   connected_components : 无向图，DFS 森林中每棵树就是一个分量
//   strong_components    : 有向图，Tarjan 算法（一次 DFS + 栈 + low-link）
// 两者都以 DFS 访问者实现，再次复用 04 的遍历骨架。

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

#include "depth_first_search.hpp"

namespace mini_graph {

namespace detail {
template <class CompMap>
struct components_recorder : default_dfs_visitor {
  CompMap comp;
  std::size_t* count;
  components_recorder(CompMap c, std::size_t* n) : comp(c), count(n) {}
  template <class V, class G> void start_vertex(V, G&) { ++*count; }
  template <class V, class G> void discover_vertex(V u, G&) { put(comp, u, *count - 1); }
};
}  // namespace detail

// comp[v] = 分量编号（0..k-1），返回分量数 k。
template <class G, class CompMap>
std::size_t connected_components(const G& g, CompMap comp) {
  static_assert(!is_directed_v<G>, "connected_components 需要无向图；有向图请用 strong_components");
  std::size_t count = 0;
  depth_first_search(g, detail::components_recorder<CompMap>(comp, &count));
  return count;
}

namespace detail {
// Tarjan：
//   disc[v]  发现时间
//   low[v]   v 的子树通过至多一条回边/横叉边能到达的、仍在栈上的最小发现时间
// 当 finish_vertex(u) 时 low[u]==disc[u]，u 是一个 SCC 的根，把栈中 u 以上的顶点弹出即为该 SCC。
// low 的更新放在 finish_edge（树边在子树完成后触发），无需递归返回值。
template <class G, class CompMap>
struct tarjan_visitor : default_dfs_visitor {
  using Vertex = typename graph_traits<G>::vertex_descriptor;
  static constexpr std::size_t unset = std::numeric_limits<std::size_t>::max();

  CompMap comp;
  std::vector<std::size_t>* disc;
  std::vector<std::size_t>* low;
  std::vector<char>* on_stack;
  std::vector<Vertex>* stack;
  std::size_t* time;
  std::size_t* count;

  template <class GG> void discover_vertex(Vertex u, GG&) {
    (*disc)[u] = (*low)[u] = (*time)++;
    stack->push_back(u);
    (*on_stack)[u] = 1;
  }
  // 灰色或黑色目标都可能是“仍在栈上”的同一 SCC 成员（灰=回边，黑=横叉边）。
  template <class E, class GG> void back_edge(E e, GG& g) { update(e, g); }
  template <class E, class GG> void forward_or_cross_edge(E e, GG& g) { update(e, g); }
  // finish_edge 对树边在子树完成后调用：用子节点 low 更新父节点。
  template <class E, class GG> void finish_edge(E e, GG& g) { update(e, g); }

  template <class GG> void finish_vertex(Vertex u, GG&) {
    if ((*low)[u] != (*disc)[u]) return;
    Vertex w;
    do {
      w = stack->back();
      stack->pop_back();
      (*on_stack)[w] = 0;
      put(comp, w, *count);
    } while (w != u);
    ++*count;
  }

 private:
  template <class E, class GG> void update(E e, GG& g) {
    Vertex u = source(e, g), v = target(e, g);
    if ((*on_stack)[v]) (*low)[u] = std::min((*low)[u], (*low)[v]);
  }
};
}  // namespace detail

// comp[v] = 强连通分量编号，返回分量数。编号按 Tarjan 完成顺序，即缩点图的逆拓扑序。
template <class G, class CompMap>
std::size_t strong_components(const G& g, CompMap comp) {
  static_assert(is_directed_v<G>, "strong_components 需要有向图");
  using Vertex = typename graph_traits<G>::vertex_descriptor;
  const std::size_t n = num_vertices(g);
  std::vector<std::size_t> disc(n), low(n);
  std::vector<char> on_stack(n, 0);
  std::vector<Vertex> stack;
  std::size_t time = 0, count = 0;
  detail::tarjan_visitor<G, CompMap> vis;
  vis.comp = comp;
  vis.disc = &disc;
  vis.low = &low;
  vis.on_stack = &on_stack;
  vis.stack = &stack;
  vis.time = &time;
  vis.count = &count;
  depth_first_search(g, vis);
  return count;
}

}  // namespace mini_graph
