#pragma once
// 访问者（Visitor）基础设施：颜色、事件标签、事件访问者（Event Visitor）。
//
// 遍历算法在若干“事件点”回调访问者。用户有两种扩展方式：
//   1. 继承 default_xxx_visitor 并“隐藏”感兴趣的成员函数（编译期多态，无虚函数）；
//   2. 组合若干“事件访问者”：每个只关心一个事件（event_filter），例如
//      record_predecessors(pred, on_tree_edge{})。

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

#include "property_map.hpp"

namespace mini_graph {

// 顶点颜色：白=未发现，灰=已发现但未完成，黑=已完成
enum class default_color_type : unsigned char { white, gray, black };

template <class Color = default_color_type>
struct color_traits {
  static constexpr Color white() { return Color::white; }
  static constexpr Color gray() { return Color::gray; }
  static constexpr Color black() { return Color::black; }
};

// ---- 事件标签 ----
struct on_initialize_vertex {};
struct on_start_vertex {};
struct on_discover_vertex {};
struct on_examine_vertex {};
struct on_finish_vertex {};
struct on_examine_edge {};
struct on_tree_edge {};
struct on_non_tree_edge {};
struct on_gray_target {};
struct on_black_target {};
struct on_back_edge {};
struct on_forward_or_cross_edge {};
struct on_finish_edge {};
struct on_edge_relaxed {};
struct on_edge_not_relaxed {};

// 把事件分发给元组中 event_filter 匹配的事件访问者（折叠表达式 + if constexpr）。
template <class Tag, class Tuple, class X, class G>
void invoke_visitors(Tuple& vis, const X& x, const G& g) {
  std::apply(
      [&](auto&... v) {
        (
            [&](auto& one) {
              using V = std::decay_t<decltype(one)>;
              if constexpr (std::is_same<typename V::event_filter, Tag>::value) one(x, g);
            }(v),
            ...);
      },
      vis);
}

// 记录前驱：通常挂在 on_tree_edge 上，pred[target] = source。
template <class PredMap, class Tag>
struct predecessor_recorder {
  using event_filter = Tag;
  PredMap pred;
  template <class E, class G>
  void operator()(const E& e, const G& g) {
    put(pred, target(e, g), source(e, g));
  }
};
template <class PredMap, class Tag>
predecessor_recorder<PredMap, Tag> record_predecessors(PredMap p, Tag) {
  return {p};
}

// 记录（无权）距离：dist[target] = dist[source] + 1。
template <class DistMap, class Tag>
struct distance_recorder {
  using event_filter = Tag;
  DistMap dist;
  template <class E, class G>
  void operator()(const E& e, const G& g) {
    put(dist, target(e, g), get(dist, source(e, g)) + 1);
  }
};
template <class DistMap, class Tag>
distance_recorder<DistMap, Tag> record_distances(DistMap d, Tag) {
  return {d};
}

// 时间戳：某个顶点事件发生时写入递增的时间（DFS 的发现/完成时间）。
template <class TimeMap, class TimeT, class Tag>
struct time_stamper {
  using event_filter = Tag;
  TimeMap tm;
  TimeT* t;
  template <class V, class G>
  void operator()(const V& v, const G&) {
    put(tm, v, ++*t);
  }
};
template <class TimeMap, class TimeT, class Tag>
time_stamper<TimeMap, TimeT, Tag> stamp_times(TimeMap tm, TimeT& t, Tag) {
  return {tm, &t};
}

// 任意可调用对象 + 事件标签：on_event<on_discover_vertex>([](auto v, auto& g){...})
template <class Tag, class F>
struct function_visitor {
  using event_filter = Tag;
  F f;
  template <class X, class G>
  void operator()(const X& x, const G& g) {
    f(x, g);
  }
};
template <class Tag, class F>
function_visitor<Tag, F> on_event(F f) {
  return {std::move(f)};
}

}  // namespace mini_graph
