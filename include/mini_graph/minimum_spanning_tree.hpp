#pragma once
// 最小生成树：Kruskal 与 Prim。
//
// Kruskal：边按权重排序，用并查集判断加入后是否成环 —— “边视角”的贪心。
// Prim   ：从一个顶点向外生长，每次选连接树内外的最小边 —— “顶点视角”的贪心。
//          它与 Dijkstra 的唯一区别是 combine：Prim 用 combine(d[u], w) = w，
//          所以 BGL 直接用 dijkstra_shortest_paths_no_init 实现 Prim。

#include <algorithm>
#include <functional>
#include <limits>
#include <vector>

#include "dijkstra_shortest_paths.hpp"
#include "disjoint_sets.hpp"

namespace mini_graph {

// 生成树的边写入 out。对非连通图得到最小生成森林。
template <class G, class OutIt, class WeightMap>
void kruskal_minimum_spanning_tree(const G& g, OutIt out, WeightMap w) {
  static_assert(!is_directed_v<G>, "最小生成树需要无向图");
  using Edge = typename graph_traits<G>::edge_descriptor;
  std::vector<Edge> es;
  for (auto e : make_range(edges(g))) es.push_back(e);
  // stable_sort：等权边保持插入顺序，结果确定。
  std::stable_sort(es.begin(), es.end(),
                   [&](const Edge& a, const Edge& b) { return get(w, a) < get(w, b); });
  disjoint_sets_with_storage ds(num_vertices(g));
  for (const Edge& e : es)
    if (ds.union_set(source(e, g), target(e, g))) *out++ = e;
}

namespace detail {
// Prim 的“松弛”：新的候选距离就是边权本身，与 d[u] 无关。
template <class T>
struct prim_combine {
  T operator()(const T&, const T& w) const { return w; }
};

// 用户的 Prim 无需访问者；但 Dijkstra 骨架需要一个，提供空实现。
struct null_dijkstra_visitor {
  template <class V, class G> void discover_vertex(V, G&) {}
  template <class V, class G> void examine_vertex(V, G&) {}
  template <class E, class G> void examine_edge(E, G&) {}
  template <class E, class G> void edge_relaxed(E, G&) {}
  template <class E, class G> void edge_not_relaxed(E, G&) {}
  template <class V, class G> void finish_vertex(V, G&) {}
};
}  // namespace detail

// 结果写入 pred：pred[v] 为 v 在树中的父节点，根（及不可达点）的 pred 为自身。
// dist[v] 为连接 v 的树边权重。
template <class G, class PredMap, class DistMap, class WeightMap>
void prim_minimum_spanning_tree(const G& g, typename graph_traits<G>::vertex_descriptor root,
                                PredMap pred, DistMap dist, WeightMap w) {
  static_assert(!is_directed_v<G>, "最小生成树需要无向图");
  using D = typename property_traits<DistMap>::value_type;
  const D inf = std::numeric_limits<D>::has_infinity ? std::numeric_limits<D>::infinity()
                                                     : std::numeric_limits<D>::max();
  auto color = make_vertex_vector_map<default_color_type>(g);
  for (auto v : make_range(vertices(g))) {
    put(dist, v, inf);
    put(pred, v, v);
    put(color, v, default_color_type::white);
  }
  put(dist, root, D{});
  detail::null_dijkstra_visitor vis;
  // 注意：Dijkstra 骨架只在白色（tree_edge）与灰色（gray_target）目标上松弛，
  // 从不触碰黑色顶点，因此已加入生成树的顶点不会被改写。
  // 零权（D{}）用于负权检查：Prim 允许负权，因此传入 -inf 让检查永远不触发。
  const D lowest = std::numeric_limits<D>::lowest();
  dijkstra_shortest_paths_no_init(g, root, pred, dist, w, std::less<D>(),
                                  detail::prim_combine<D>(), lowest, vis, color);
}

}  // namespace mini_graph
