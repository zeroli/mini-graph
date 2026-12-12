#pragma once
// 边松弛（relax）：所有单源最短路算法的公共原语。
//
//   若 d[u] + w(u,v) < d[v]，则 d[v] = d[u] + w(u,v)，p[v] = u，返回 true。
//
// 比较与加法都做成可替换的函数对象（closed_plus / std::less），
// 这样同一套算法可以用于“最小瓶颈路”“最可靠路径”等其他半环。

#include <functional>
#include <limits>

#include "graph_traits.hpp"
#include "property_map.hpp"

namespace mini_graph {

// 带“无穷大”饱和的加法：inf + x == inf，避免整数溢出。
template <class T>
struct closed_plus {
  T inf;
  explicit closed_plus(T i = std::numeric_limits<T>::max()) : inf(i) {}
  T operator()(const T& a, const T& b) const {
    if (a == inf || b == inf) return inf;
    return a + b;
  }
};

template <class G, class WeightMap, class PredMap, class DistMap, class Combine, class Compare>
bool relax(typename graph_traits<G>::edge_descriptor e, const G& g, WeightMap w, PredMap p,
           DistMap d, Combine combine, Compare compare) {
  auto u = source(e, g), v = target(e, g);
  auto du = get(d, u);
  auto candidate = combine(du, get(w, e));
  if (compare(candidate, get(d, v))) {
    put(d, v, candidate);
    put(p, v, u);
    return true;
  }
  // 无向图：边也可以反向松弛（u 作为 v 的后继）。
  if constexpr (!is_directed_v<G>) {
    auto cand2 = combine(get(d, v), get(w, e));
    if (compare(cand2, du)) {
      put(d, u, cand2);
      put(p, u, v);
      return true;
    }
  }
  return false;
}

// 仅从 source 到 target 方向松弛，不考虑无向图的反向（Dijkstra 中使用）。
template <class G, class WeightMap, class PredMap, class DistMap, class Combine, class Compare>
bool relax_target(typename graph_traits<G>::edge_descriptor e, const G& g, WeightMap w, PredMap p,
                  DistMap d, Combine combine, Compare compare) {
  auto u = source(e, g), v = target(e, g);
  auto candidate = combine(get(d, u), get(w, e));
  if (compare(candidate, get(d, v))) {
    put(d, v, candidate);
    put(p, v, u);
    return true;
  }
  return false;
}

}  // namespace mini_graph
