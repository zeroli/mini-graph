#pragma once
// Dijkstra 单源最短路径（非负权）。
//
// 实现方式完全复刻 BGL：
//   breadth_first_visit(骨架) + d_ary_heap_indirect(按距离排序的可修改堆)
//   + 一个内部 BFS 访问者，在 tree_edge 上松弛并 push，在 gray_target 上松弛并 decrease-key。
// 用户的 dijkstra_visitor 被这个内部访问者包装起来，接收 edge_relaxed 等事件。

#include <functional>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <utility>

#include "breadth_first_search.hpp"
#include "d_ary_heap.hpp"
#include "relax.hpp"

namespace mini_graph {

struct negative_edge : std::invalid_argument {
  negative_edge() : std::invalid_argument("negative edge weight in dijkstra") {}
};

template <class Visitors = std::tuple<>>
class dijkstra_visitor {
 public:
  dijkstra_visitor() = default;
  explicit dijkstra_visitor(Visitors v) : vis_(std::move(v)) {}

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

using default_dijkstra_visitor = dijkstra_visitor<>;

template <class... Vs>
dijkstra_visitor<std::tuple<Vs...>> make_dijkstra_visitor(Vs... vs) {
  return dijkstra_visitor<std::tuple<Vs...>>(std::make_tuple(std::move(vs)...));
}

namespace detail {

// 把 Dijkstra 语义翻译成 BFS 事件。
template <class UserVis, class Queue, class WeightMap, class PredMap, class DistMap, class Combine,
          class Compare>
struct dijkstra_bfs_visitor {
  UserVis& vis;
  Queue& Q;
  WeightMap w;
  PredMap p;
  DistMap d;
  Combine combine;
  Compare compare;
  typename property_traits<DistMap>::value_type zero;

  template <class E, class G>
  void examine_edge(E e, G& g) {
    // 非负权检查：若 w(e) < 0，则 combine(zero, w) < zero。
    if (compare(combine(zero, get(w, e)), zero)) throw negative_edge();
    vis.examine_edge(e, g);
  }
  // 目标为白：首次到达，松弛后入堆（breadth_first_visit 会 push）。
  template <class E, class G>
  void tree_edge(E e, G& g) {
    if (relax_target(e, g, w, p, d, combine, compare)) vis.edge_relaxed(e, g);
    else vis.edge_not_relaxed(e, g);
  }
  // 目标为灰：已在堆中，若找到更短路径则 decrease-key。
  // 正在被检查的顶点 u 自身也是灰色但已出堆（自环 u->u），此时不能松弛。
  template <class E, class G>
  void gray_target(E e, G& g) {
    if (Q.contains(target(e, g)) && relax_target(e, g, w, p, d, combine, compare)) {
      Q.update(target(e, g));
      vis.edge_relaxed(e, g);
    } else {
      vis.edge_not_relaxed(e, g);
    }
  }
  template <class E, class G> void black_target(E, G&) {}
  template <class E, class G> void non_tree_edge(E, G&) {}
  template <class V, class G> void initialize_vertex(V, G&) {}
  template <class V, class G> void discover_vertex(V u, G& g) { vis.discover_vertex(u, g); }
  template <class V, class G> void examine_vertex(V u, G& g) { vis.examine_vertex(u, g); }
  template <class V, class G> void finish_vertex(V u, G& g) { vis.finish_vertex(u, g); }
};

}  // namespace detail

// 不做初始化的版本：调用者已设置好 dist/pred/color（可用于增量计算或多源）。
template <class G, class PredMap, class DistMap, class WeightMap, class Compare, class Combine,
          class Visitor, class ColorMap>
void dijkstra_shortest_paths_no_init(const G& g, typename graph_traits<G>::vertex_descriptor s,
                                     PredMap pred, DistMap dist, WeightMap weight, Compare compare,
                                     Combine combine,
                                     typename property_traits<DistMap>::value_type zero,
                                     Visitor& vis, ColorMap color) {
  using Vertex = typename graph_traits<G>::vertex_descriptor;
  auto index_in_heap = make_vertex_vector_map<std::size_t>(g, std::size_t(-1));
  using Heap = d_ary_heap_indirect<Vertex, 4, decltype(index_in_heap), DistMap, Compare>;
  Heap Q(dist, index_in_heap, compare);
  detail::dijkstra_bfs_visitor<Visitor, Heap, WeightMap, PredMap, DistMap, Combine, Compare> bv{
      vis, Q, weight, pred, dist, combine, compare, zero};
  breadth_first_visit(g, s, Q, bv, color);
}

// 完整版本：dist 初始化为 inf，pred[v]=v，dist[s]=zero。
template <class G, class PredMap, class DistMap, class WeightMap, class Visitor>
void dijkstra_shortest_paths(const G& g, typename graph_traits<G>::vertex_descriptor s,
                             PredMap pred, DistMap dist, WeightMap weight, Visitor vis) {
  using D = typename property_traits<DistMap>::value_type;
  const D inf = std::numeric_limits<D>::has_infinity ? std::numeric_limits<D>::infinity()
                                                     : std::numeric_limits<D>::max();
  auto color = make_vertex_vector_map<default_color_type>(g);
  for (auto v : make_range(vertices(g))) {
    vis.initialize_vertex(v, g);
    put(dist, v, inf);
    put(pred, v, v);
    put(color, v, default_color_type::white);
  }
  put(dist, s, D{});
  dijkstra_shortest_paths_no_init(g, s, pred, dist, weight, std::less<D>(), closed_plus<D>(inf),
                                  D{}, vis, color);
}

template <class G, class PredMap, class DistMap, class WeightMap>
void dijkstra_shortest_paths(const G& g, typename graph_traits<G>::vertex_descriptor s,
                             PredMap pred, DistMap dist, WeightMap weight) {
  dijkstra_shortest_paths(g, s, pred, dist, weight, default_dijkstra_visitor());
}

}  // namespace mini_graph
