#pragma once
// 广度优先搜索（BFS）。
//
// breadth_first_visit 是“通用的优先级遍历骨架”：
//   - Buffer 为 FIFO 队列时，它就是 BFS；
//   - Buffer 为按距离排序的可修改堆时，它就是 Dijkstra / Prim（见后续提交）。

#include <deque>
#include <tuple>
#include <utility>

#include "graph_traits.hpp"
#include "property_map.hpp"
#include "visitors.hpp"

namespace mini_graph {

// BFS 访问者：把每个事件转发给一组事件访问者。
// default_bfs_visitor 是空列表；用户可继承它并隐藏想要的成员函数。
template <class Visitors = std::tuple<>>
class bfs_visitor {
 public:
  bfs_visitor() = default;
  explicit bfs_visitor(Visitors v) : vis_(std::move(v)) {}

  template <class V, class G> void initialize_vertex(V u, G& g) { invoke_visitors<on_initialize_vertex>(vis_, u, g); }
  template <class V, class G> void discover_vertex(V u, G& g) { invoke_visitors<on_discover_vertex>(vis_, u, g); }
  template <class V, class G> void examine_vertex(V u, G& g) { invoke_visitors<on_examine_vertex>(vis_, u, g); }
  template <class E, class G> void examine_edge(E e, G& g) { invoke_visitors<on_examine_edge>(vis_, e, g); }
  template <class E, class G> void tree_edge(E e, G& g) { invoke_visitors<on_tree_edge>(vis_, e, g); }
  template <class E, class G> void non_tree_edge(E e, G& g) { invoke_visitors<on_non_tree_edge>(vis_, e, g); }
  template <class E, class G> void gray_target(E e, G& g) { invoke_visitors<on_gray_target>(vis_, e, g); }
  template <class E, class G> void black_target(E e, G& g) { invoke_visitors<on_black_target>(vis_, e, g); }
  template <class V, class G> void finish_vertex(V u, G& g) { invoke_visitors<on_finish_vertex>(vis_, u, g); }

 private:
  Visitors vis_;
};

using default_bfs_visitor = bfs_visitor<>;

template <class... Vs>
bfs_visitor<std::tuple<Vs...>> make_bfs_visitor(Vs... vs) {
  return bfs_visitor<std::tuple<Vs...>>(std::make_tuple(std::move(vs)...));
}

// 与 boost::queue 接口一致的 FIFO 缓冲：push / top / pop / empty。
template <class T>
class fifo_queue {
 public:
  void push(const T& x) { q_.push_back(x); }
  const T& top() const { return q_.front(); }
  void pop() { q_.pop_front(); }
  bool empty() const { return q_.empty(); }

 private:
  std::deque<T> q_;
};

// 从 [first,last) 中的源点开始访问（不初始化颜色），支持多源。
template <class G, class SourceIt, class Buffer, class Visitor, class ColorMap>
void breadth_first_visit(const G& g, SourceIt first, SourceIt last, Buffer& Q, Visitor& vis,
                         ColorMap color) {
  using Color = color_traits<typename property_traits<ColorMap>::value_type>;
  for (; first != last; ++first) {
    auto s = *first;
    put(color, s, Color::gray());
    vis.discover_vertex(s, g);
    Q.push(s);
  }
  while (!Q.empty()) {
    auto u = Q.top();
    Q.pop();
    vis.examine_vertex(u, g);
    for (auto e : make_range(out_edges(u, g))) {
      auto v = target(e, g);
      vis.examine_edge(e, g);
      auto c = get(color, v);
      if (c == Color::white()) {
        vis.tree_edge(e, g);
        put(color, v, Color::gray());
        vis.discover_vertex(v, g);
        Q.push(v);
      } else {
        vis.non_tree_edge(e, g);
        if (c == Color::gray())
          vis.gray_target(e, g);
        else
          vis.black_target(e, g);
      }
    }
    put(color, u, Color::black());
    vis.finish_vertex(u, g);
  }
}

template <class G, class Buffer, class Visitor, class ColorMap>
void breadth_first_visit(const G& g, typename graph_traits<G>::vertex_descriptor s, Buffer& Q,
                         Visitor& vis, ColorMap color) {
  auto* p = &s;
  breadth_first_visit(g, p, p + 1, Q, vis, color);
}

// 完整 BFS：先把所有顶点涂白并调用 initialize_vertex，再从 s 开始访问。
template <class G, class Visitor, class ColorMap>
void breadth_first_search(const G& g, typename graph_traits<G>::vertex_descriptor s, Visitor vis,
                          ColorMap color) {
  using Color = color_traits<typename property_traits<ColorMap>::value_type>;
  for (auto v : make_range(vertices(g))) {
    vis.initialize_vertex(v, g);
    put(color, v, Color::white());
  }
  fifo_queue<typename graph_traits<G>::vertex_descriptor> Q;
  breadth_first_visit(g, s, Q, vis, color);
}

// 省略颜色映射时，内部创建一个。
template <class G, class Visitor = default_bfs_visitor>
void breadth_first_search(const G& g, typename graph_traits<G>::vertex_descriptor s,
                          Visitor vis = Visitor()) {
  breadth_first_search(g, s, vis, make_vertex_vector_map<default_color_type>(g));
}

}  // namespace mini_graph
