#pragma once
// Bellman-Ford（允许负权，检测负环）与 DAG 最短路（拓扑序 + 一次松弛）。
//
// 两者都只依赖 relax 原语，体现了“算法 = 遍历顺序 + 松弛”的统一视角：
//   Dijkstra     : 按距离从小到大的顺序松弛（堆）
//   Bellman-Ford : 不讲顺序，所有边松弛 V-1 轮
//   DAG          : 按拓扑序松弛，一轮即可

#include <algorithm>
#include <functional>
#include <iterator>
#include <limits>
#include <vector>

#include "depth_first_search.hpp"
#include "relax.hpp"

namespace mini_graph {

namespace detail {
template <class D>
D infinity_of() {
  return std::numeric_limits<D>::has_infinity ? std::numeric_limits<D>::infinity()
                                              : std::numeric_limits<D>::max();
}
}  // namespace detail

// 返回 false 表示存在从源点可达的负环。需要 EdgeListGraph（edges(g)）。
// 调用者负责初始化 dist（dist[s]=0，其余为 inf）与 pred；N 为最大轮数（通常为顶点数）。
// （Boost 用同名重载区分；本库顶点描述符也是 size_t，会与源点版本冲突，故改名。）
template <class G, class WeightMap, class PredMap, class DistMap>
bool bellman_ford_shortest_paths_no_init(const G& g, std::size_t N, WeightMap w, PredMap p,
                                         DistMap d) {
  using D = typename property_traits<DistMap>::value_type;
  closed_plus<D> combine(detail::infinity_of<D>());
  std::less<D> compare;
  for (std::size_t k = 0; k < N; ++k) {
    bool any = false;
    for (auto e : make_range(edges(g)))
      if (relax(e, g, w, p, d, combine, compare)) any = true;
    if (!any) break;  // 提前收敛
  }
  // 再检查一轮：若仍能松弛，则存在负环。
  for (auto e : make_range(edges(g))) {
    auto u = source(e, g), v = target(e, g);
    if (compare(combine(get(d, u), get(w, e)), get(d, v))) return false;
    if constexpr (!is_directed_v<G>)
      if (compare(combine(get(d, v), get(w, e)), get(d, u))) return false;
  }
  return true;
}

// 便捷版本：自动初始化。
template <class G, class WeightMap, class PredMap, class DistMap>
bool bellman_ford_shortest_paths(const G& g, typename graph_traits<G>::vertex_descriptor s,
                                 WeightMap w, PredMap p, DistMap d) {
  using D = typename property_traits<DistMap>::value_type;
  for (auto v : make_range(vertices(g))) {
    put(d, v, detail::infinity_of<D>());
    put(p, v, v);
  }
  put(d, s, D{});
  return bellman_ford_shortest_paths_no_init(g, num_vertices(g), w, p, d);
}

// DAG 最短路：O(V+E)，允许负权。图中存在环时抛 not_a_dag。
template <class G, class WeightMap, class PredMap, class DistMap>
void dag_shortest_paths(const G& g, typename graph_traits<G>::vertex_descriptor s, WeightMap w,
                        PredMap p, DistMap d) {
  using D = typename property_traits<DistMap>::value_type;
  using Vertex = typename graph_traits<G>::vertex_descriptor;
  std::vector<Vertex> order;
  topological_sort(g, std::back_inserter(order));
  std::reverse(order.begin(), order.end());
  const D inf = detail::infinity_of<D>();
  for (auto v : make_range(vertices(g))) {
    put(d, v, inf);
    put(p, v, v);
  }
  put(d, s, D{});
  closed_plus<D> combine(inf);
  std::less<D> compare;
  for (Vertex u : order) {
    if (get(d, u) == inf) continue;  // s 之前或不可达
    for (auto e : make_range(out_edges(u, g))) relax_target(e, g, w, p, d, combine, compare);
  }
}

}  // namespace mini_graph
