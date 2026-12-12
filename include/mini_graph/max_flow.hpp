#pragma once
// 最大流：Edmonds-Karp（BFS 找最短增广路的 Ford-Fulkerson）。
//
// 与 BGL 的约定一致：
//   - 图是有向图，每条边 e 都必须有一条反向边 rev[e]（容量通常为 0）；
//   - capacity[e]：容量；residual[e]：残量（算法输出），流量 = capacity - residual；
//   - 残量网络 = filtered_graph(g, residual > 0) —— 直接复用 11 的适配器，无需另建图。

#include <algorithm>
#include <limits>
#include <vector>

#include "breadth_first_search.hpp"
#include "graph_adaptors.hpp"

namespace mini_graph {

// 辅助函数：添加 u->v（容量 cap）及其反向边 v->u（容量 0），并登记 rev 映射。
template <class G, class CapMap, class RevMap, class T>
typename graph_traits<G>::edge_descriptor add_flow_edge(
    typename graph_traits<G>::vertex_descriptor u, typename graph_traits<G>::vertex_descriptor v,
    T cap, G& g, CapMap capacity, RevMap rev) {
  auto e = add_edge(u, v, g).first;
  auto r = add_edge(v, u, g).first;
  put(capacity, e, cap);
  put(capacity, r, T{});
  put(rev, e, r);
  put(rev, r, e);
  return e;
}

namespace detail {
template <class ResMap>
struct residual_positive {
  ResMap res;
  template <class E>
  bool operator()(const E& e) const {
    return get(res, e) > 0;
  }
};
}  // namespace detail

// 返回最大流值。结束后 residual 给出每条边的残量；
// 从 s 在残量网络中可达的顶点集合即为最小割的 S 侧（见 min_cut_source_side）。
template <class G, class CapMap, class ResMap, class RevMap>
typename property_traits<CapMap>::value_type edmonds_karp_max_flow(
    const G& g, typename graph_traits<G>::vertex_descriptor s,
    typename graph_traits<G>::vertex_descriptor t, CapMap capacity, ResMap residual, RevMap rev) {
  static_assert(is_directed_v<G>, "最大流需要有向图（每条边配一条反向边）");
  using T = typename property_traits<CapMap>::value_type;
  using Vertex = typename graph_traits<G>::vertex_descriptor;
  using Edge = typename graph_traits<G>::edge_descriptor;

  for (auto e : make_range(edges(g))) put(residual, e, get(capacity, e));

  detail::residual_positive<ResMap> pos{residual};
  filtered_graph<const G, detail::residual_positive<ResMap>> rg(g, pos);

  std::vector<Edge> pred_edge(num_vertices(g));
  auto color = make_vertex_vector_map<default_color_type>(g);
  auto record = on_event<on_tree_edge>(
      [&](const Edge& e, const auto& gg) { pred_edge[target(e, gg)] = e; });

  T flow{};
  for (;;) {
    // 1) 在残量网络上 BFS，找一条边数最少的增广路
    breadth_first_search(rg, s, make_bfs_visitor(record), color);
    if (get(color, t) == default_color_type::white) break;

    // 2) 沿前驱边回溯，求瓶颈容量
    T delta = std::numeric_limits<T>::max();
    for (Vertex v = t; v != s; v = source(pred_edge[v], g))
      delta = std::min(delta, get(residual, pred_edge[v]));

    // 3) 增广：正向边残量减少，反向边残量增加
    for (Vertex v = t; v != s; v = source(pred_edge[v], g)) {
      Edge e = pred_edge[v];
      put(residual, e, get(residual, e) - delta);
      Edge r = get(rev, e);
      put(residual, r, get(residual, r) + delta);
    }
    flow += delta;
  }
  return flow;
}

// 最小割的 S 侧：在最终残量网络中从 s 可达的顶点。
template <class G, class ResMap>
std::vector<bool> min_cut_source_side(const G& g, typename graph_traits<G>::vertex_descriptor s,
                                      ResMap residual) {
  detail::residual_positive<ResMap> pos{residual};
  filtered_graph<const G, detail::residual_positive<ResMap>> rg(g, pos);
  auto color = make_vertex_vector_map<default_color_type>(g);
  breadth_first_search(rg, s, default_bfs_visitor(), color);
  std::vector<bool> side(num_vertices(g));
  for (auto v : make_range(vertices(g))) side[v] = get(color, v) != default_color_type::white;
  return side;
}

}  // namespace mini_graph
