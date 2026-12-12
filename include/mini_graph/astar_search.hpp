#pragma once
// A* 搜索：Dijkstra + 启发式函数 h(v)（对到目标距离的估计）。
//
// 堆按 f(v) = g(v) + h(v) 排序（g 即 dist），其余与 Dijkstra 相同。
// 同样建立在 breadth_first_visit 骨架上，仅换了“堆的排序键”与内部访问者。
//
// h 可采纳（不高估）时结果最优；h 还满足一致性（三角不等式）时每个顶点只出堆一次。
// 对不一致的 h，本实现会在 black_target 上“重新打开”顶点，仍保证最优。
//
// 提前终止：用户访问者在 examine_vertex(goal) 时抛出异常（惯用法，Boost 同样如此）。

#include <functional>
#include <limits>
#include <tuple>
#include <utility>

#include "breadth_first_search.hpp"
#include "d_ary_heap.hpp"
#include "relax.hpp"

namespace mini_graph {

template <class Visitors = std::tuple<>>
class astar_visitor {
 public:
  astar_visitor() = default;
  explicit astar_visitor(Visitors v) : vis_(std::move(v)) {}

  template <class V, class G> void initialize_vertex(V u, G& g) { invoke_visitors<on_initialize_vertex>(vis_, u, g); }
  template <class V, class G> void discover_vertex(V u, G& g) { invoke_visitors<on_discover_vertex>(vis_, u, g); }
  template <class V, class G> void examine_vertex(V u, G& g) { invoke_visitors<on_examine_vertex>(vis_, u, g); }
  template <class E, class G> void examine_edge(E e, G& g) { invoke_visitors<on_examine_edge>(vis_, e, g); }
  template <class E, class G> void edge_relaxed(E e, G& g) { invoke_visitors<on_edge_relaxed>(vis_, e, g); }
  template <class E, class G> void edge_not_relaxed(E e, G& g) { invoke_visitors<on_edge_not_relaxed>(vis_, e, g); }
  template <class V, class G> void finish_vertex(V u, G& g) { invoke_visitors<on_finish_vertex>(vis_, u, g); }

 private:
  Visitors vis_;
};

using default_astar_visitor = astar_visitor<>;

template <class... Vs>
astar_visitor<std::tuple<Vs...>> make_astar_visitor(Vs... vs) {
  return astar_visitor<std::tuple<Vs...>>(std::make_tuple(std::move(vs)...));
}

// 抛出它以提前结束搜索。
struct found_goal {};

namespace detail {

template <class UserVis, class Queue, class H, class WeightMap, class PredMap, class DistMap,
          class CostMap, class ColorMap>
struct astar_bfs_visitor {
  using D = typename property_traits<DistMap>::value_type;
  UserVis& vis;
  Queue& Q;
  H h;
  WeightMap w;
  PredMap p;
  DistMap d;
  CostMap cost;
  ColorMap color;
  closed_plus<D> combine;

  template <class E, class G>
  bool relax_and_cost(E e, G& g) {
    if (!relax_target(e, g, w, p, d, combine, std::less<D>())) {
      vis.edge_not_relaxed(e, g);
      return false;
    }
    auto v = target(e, g);
    put(cost, v, combine(get(d, v), h(v)));
    vis.edge_relaxed(e, g);
    return true;
  }

  template <class E, class G> void examine_edge(E e, G& g) { vis.examine_edge(e, g); }
  // 白：首次到达，计算 f 后由骨架 push。
  template <class E, class G> void tree_edge(E e, G& g) { relax_and_cost(e, g); }
  // 灰：在堆中，f 变小则 decrease-key。
  template <class E, class G>
  void gray_target(E e, G& g) {
    if (Q.contains(target(e, g)) && relax_and_cost(e, g)) Q.update(target(e, g));
  }
  // 黑：已关闭；若找到更短路径（启发式不一致时可能发生）则重新打开。
  template <class E, class G>
  void black_target(E e, G& g) {
    if (relax_and_cost(e, g)) {
      put(color, target(e, g), default_color_type::gray);
      Q.push(target(e, g));
    }
  }
  template <class E, class G> void non_tree_edge(E, G&) {}
  template <class V, class G> void initialize_vertex(V, G&) {}
  template <class V, class G> void discover_vertex(V u, G& g) { vis.discover_vertex(u, g); }
  template <class V, class G> void examine_vertex(V u, G& g) { vis.examine_vertex(u, g); }
  template <class V, class G> void finish_vertex(V u, G& g) { vis.finish_vertex(u, g); }
};

}  // namespace detail

// h：可调用对象 h(v) -> 距离类型。cost[v] 输出 f 值。
// 若访问者抛出 found_goal，搜索提前结束（异常被内部吞掉），返回 true；否则返回 false。
template <class G, class H, class PredMap, class DistMap, class CostMap, class WeightMap,
          class Visitor>
bool astar_search(const G& g, typename graph_traits<G>::vertex_descriptor s, H h, PredMap pred,
                  DistMap dist, CostMap cost, WeightMap weight, Visitor vis) {
  using Vertex = typename graph_traits<G>::vertex_descriptor;
  using D = typename property_traits<DistMap>::value_type;
  const D inf = std::numeric_limits<D>::has_infinity ? std::numeric_limits<D>::infinity()
                                                     : std::numeric_limits<D>::max();
  auto color = make_vertex_vector_map<default_color_type>(g);
  for (auto v : make_range(vertices(g))) {
    vis.initialize_vertex(v, g);
    put(dist, v, inf);
    put(cost, v, inf);
    put(pred, v, v);
    put(color, v, default_color_type::white);
  }
  put(dist, s, D{});
  put(cost, s, h(s));

  auto index_in_heap = make_vertex_vector_map<std::size_t>(g, std::size_t(-1));
  using Heap = d_ary_heap_indirect<Vertex, 4, decltype(index_in_heap), CostMap>;
  Heap Q(cost, index_in_heap);
  detail::astar_bfs_visitor<Visitor, Heap, H, WeightMap, PredMap, DistMap, CostMap,
                            decltype(color)>
      bv{vis, Q, h, weight, pred, dist, cost, color, closed_plus<D>(inf)};
  try {
    breadth_first_visit(g, s, Q, bv, color);
  } catch (const found_goal&) {
    return true;
  }
  return false;
}

template <class G, class H, class PredMap, class DistMap, class CostMap, class WeightMap>
bool astar_search(const G& g, typename graph_traits<G>::vertex_descriptor s, H h, PredMap pred,
                  DistMap dist, CostMap cost, WeightMap weight) {
  return astar_search(g, s, h, pred, dist, cost, weight, default_astar_visitor());
}

}  // namespace mini_graph
