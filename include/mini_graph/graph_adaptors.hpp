#pragma once
// 图适配器：不复制数据，只改变“看图的方式”。
//
//   reverse_graph<G>                 : 把每条边反向（需要 BidirectionalGraph）
//   filtered_graph<G, EP, VP>        : 只保留满足谓词的边与顶点
//
// 适配器本身也满足图概念（graph_traits + 自由函数），因此可以：
//   - 直接交给任何算法；
//   - 互相嵌套，例如 filtered_graph<reverse_graph<G>, ...>。

#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

#include "graph_traits.hpp"

namespace mini_graph {

// ---- 通用迭代器工具 ----

// 只产出满足谓词的元素。
template <class Pred, class It>
class filter_iterator {
 public:
  using iterator_category = std::forward_iterator_tag;
  using value_type = typename std::iterator_traits<It>::value_type;
  using difference_type = std::ptrdiff_t;
  using pointer = const value_type*;
  using reference = value_type;

  filter_iterator() = default;
  filter_iterator(Pred p, It cur, It end) : p_(p), cur_(cur), end_(end) { skip(); }

  value_type operator*() const { return *cur_; }
  filter_iterator& operator++() { ++cur_; skip(); return *this; }
  filter_iterator operator++(int) { auto t = *this; ++*this; return t; }
  friend bool operator==(const filter_iterator& a, const filter_iterator& b) { return a.cur_ == b.cur_; }
  friend bool operator!=(const filter_iterator& a, const filter_iterator& b) { return a.cur_ != b.cur_; }

 private:
  void skip() {
    while (cur_ != end_ && !p_(*cur_)) ++cur_;
  }
  Pred p_{};
  It cur_{}, end_{};
};

// 把边描述符的 source/target 交换（id 不变）。
template <class It>
class reversed_edge_iterator {
 public:
  using iterator_category = std::forward_iterator_tag;
  using value_type = typename std::iterator_traits<It>::value_type;
  using difference_type = std::ptrdiff_t;
  using pointer = const value_type*;
  using reference = value_type;

  reversed_edge_iterator() = default;
  explicit reversed_edge_iterator(It it) : it_(it) {}

  value_type operator*() const {
    value_type e = *it_;
    std::swap(e.m_source, e.m_target);
    return e;
  }
  reversed_edge_iterator& operator++() { ++it_; return *this; }
  reversed_edge_iterator operator++(int) { auto t = *this; ++it_; return t; }
  friend bool operator==(const reversed_edge_iterator& a, const reversed_edge_iterator& b) { return a.it_ == b.it_; }
  friend bool operator!=(const reversed_edge_iterator& a, const reversed_edge_iterator& b) { return a.it_ != b.it_; }

 private:
  It it_{};
};

// =============================== reverse_graph ===============================
//
// 边描述符与底层图相同，只是端点互换。所有底层存储的边属性都按 id 寻址，
// 因此 rg[e]、get(edge_index, rg) 以及外部边属性映射都可以原样使用。
template <class G>
class reverse_graph {
  using Base = std::remove_const_t<G>;
  using BT = graph_traits<Base>;

 public:
  static_assert(is_bidirectional_v<Base>, "reverse_graph 需要 BidirectionalGraph（例如 bidirectionalS）");

  using vertex_descriptor = typename BT::vertex_descriptor;
  using edge_descriptor = typename BT::edge_descriptor;
  using directed_category = typename BT::directed_category;
  using edge_parallel_category = typename BT::edge_parallel_category;
  using vertices_size_type = typename BT::vertices_size_type;
  using edges_size_type = typename BT::edges_size_type;
  using degree_size_type = typename BT::degree_size_type;
  using vertex_property_type = typename Base::vertex_property_type;
  using edge_property_type = typename Base::edge_property_type;

  using vertex_iterator = typename BT::vertex_iterator;
  using out_edge_iterator = reversed_edge_iterator<typename BT::in_edge_iterator>;
  using in_edge_iterator = reversed_edge_iterator<typename BT::out_edge_iterator>;
  using edge_iterator = reversed_edge_iterator<typename BT::edge_iterator>;
  using adjacency_iterator = adjacency_iterator_adaptor<reverse_graph, out_edge_iterator>;

  static vertex_descriptor null_vertex() { return BT::null_vertex(); }

  explicit reverse_graph(G& g) : m_g(g) {}

  decltype(auto) operator[](vertex_descriptor v) const { return m_g[v]; }
  decltype(auto) operator[](const edge_descriptor& e) const { return m_g[e]; }

  G& m_g;
};

template <class G>
reverse_graph<const G> make_reverse_graph(const G& g) {
  return reverse_graph<const G>(g);
}
template <class G>
reverse_graph<G> make_reverse_graph(G& g) {
  return reverse_graph<G>(g);
}

#define MG_RG_TPL template <class G>
#define MG_RG reverse_graph<G>

MG_RG_TPL std::size_t num_vertices(const MG_RG& g) { return num_vertices(g.m_g); }
MG_RG_TPL std::size_t num_edges(const MG_RG& g) { return num_edges(g.m_g); }
MG_RG_TPL std::size_t edge_index_bound(const MG_RG& g) { return edge_index_bound(g.m_g); }
MG_RG_TPL auto vertices(const MG_RG& g) { return vertices(g.m_g); }

MG_RG_TPL
std::pair<typename MG_RG::edge_iterator, typename MG_RG::edge_iterator> edges(const MG_RG& g) {
  auto r = edges(g.m_g);
  using It = typename MG_RG::edge_iterator;
  return {It(r.first), It(r.second)};
}

MG_RG_TPL
auto source(const typename MG_RG::edge_descriptor& e, const MG_RG&) { return e.m_source; }
MG_RG_TPL
auto target(const typename MG_RG::edge_descriptor& e, const MG_RG&) { return e.m_target; }

MG_RG_TPL
std::pair<typename MG_RG::out_edge_iterator, typename MG_RG::out_edge_iterator> out_edges(
    typename MG_RG::vertex_descriptor v, const MG_RG& g) {
  auto r = in_edges(v, g.m_g);
  using It = typename MG_RG::out_edge_iterator;
  return {It(r.first), It(r.second)};
}

MG_RG_TPL
std::pair<typename MG_RG::in_edge_iterator, typename MG_RG::in_edge_iterator> in_edges(
    typename MG_RG::vertex_descriptor v, const MG_RG& g) {
  auto r = out_edges(v, g.m_g);
  using It = typename MG_RG::in_edge_iterator;
  return {It(r.first), It(r.second)};
}

MG_RG_TPL std::size_t out_degree(typename MG_RG::vertex_descriptor v, const MG_RG& g) { return in_degree(v, g.m_g); }
MG_RG_TPL std::size_t in_degree(typename MG_RG::vertex_descriptor v, const MG_RG& g) { return out_degree(v, g.m_g); }

MG_RG_TPL
std::pair<typename MG_RG::adjacency_iterator, typename MG_RG::adjacency_iterator>
adjacent_vertices(typename MG_RG::vertex_descriptor v, const MG_RG& g) {
  auto r = out_edges(v, g);
  using It = typename MG_RG::adjacency_iterator;
  return {It(r.first, &g), It(r.second, &g)};
}

MG_RG_TPL
std::pair<typename MG_RG::edge_descriptor, bool> edge(typename MG_RG::vertex_descriptor u,
                                                      typename MG_RG::vertex_descriptor v,
                                                      const MG_RG& g) {
  auto r = edge(v, u, g.m_g);
  std::swap(r.first.m_source, r.first.m_target);
  return r;
}

#undef MG_RG_TPL
#undef MG_RG

// =============================== filtered_graph ===============================

struct keep_all {
  template <class T>
  bool operator()(const T&) const { return true; }
};

// 边谓词 + 顶点谓词。边被保留 ⇔ 边谓词为真且两个端点都被保留。
//
// 注意：与 Boost 一致，num_vertices / num_edges 返回 *底层图* 的数量（O(1)），
// 这样以顶点下标为键的外部属性映射仍然大小正确；真正的顶点集合以 vertices(fg) 为准。
template <class G, class EdgePred, class VertexPred = keep_all>
class filtered_graph {
  using BT = graph_traits<std::remove_const_t<G>>;

 public:
  using vertex_descriptor = typename BT::vertex_descriptor;
  using edge_descriptor = typename BT::edge_descriptor;
  using directed_category = typename BT::directed_category;
  using edge_parallel_category = typename BT::edge_parallel_category;
  using vertices_size_type = typename BT::vertices_size_type;
  using edges_size_type = typename BT::edges_size_type;
  using degree_size_type = typename BT::degree_size_type;
  using vertex_property_type = typename std::remove_const_t<G>::vertex_property_type;
  using edge_property_type = typename std::remove_const_t<G>::edge_property_type;

  // 组合后的边谓词：持有指向适配器的指针以读取两个谓词与底层图。
  struct edge_ok {
    const filtered_graph* fg = nullptr;
    bool operator()(const edge_descriptor& e) const {
      return fg->m_ep(e) && fg->m_vp(source(e, fg->m_g)) && fg->m_vp(target(e, fg->m_g));
    }
  };
  struct vertex_ok {
    const filtered_graph* fg = nullptr;
    bool operator()(const vertex_descriptor& v) const { return fg->m_vp(v); }
  };

  using vertex_iterator = filter_iterator<vertex_ok, typename BT::vertex_iterator>;
  using edge_iterator = filter_iterator<edge_ok, typename BT::edge_iterator>;
  using out_edge_iterator = filter_iterator<edge_ok, typename BT::out_edge_iterator>;
  using in_edge_iterator = std::conditional_t<std::is_void<typename BT::in_edge_iterator>::value,
                                              void,
                                              filter_iterator<edge_ok, typename BT::in_edge_iterator>>;
  using adjacency_iterator = adjacency_iterator_adaptor<filtered_graph, out_edge_iterator>;

  static vertex_descriptor null_vertex() { return BT::null_vertex(); }

  filtered_graph(G& g, EdgePred ep, VertexPred vp = VertexPred()) : m_g(g), m_ep(ep), m_vp(vp) {}

  // 适配器按地址被迭代器引用，禁止拷贝/移动以避免悬垂指针。
  filtered_graph(const filtered_graph&) = delete;
  filtered_graph& operator=(const filtered_graph&) = delete;

  decltype(auto) operator[](vertex_descriptor v) const { return m_g[v]; }
  decltype(auto) operator[](const edge_descriptor& e) const { return m_g[e]; }

  G& m_g;
  EdgePred m_ep;
  VertexPred m_vp;
};

#define MG_FG_TPL template <class G, class EP, class VP>
#define MG_FG filtered_graph<G, EP, VP>

MG_FG_TPL std::size_t num_vertices(const MG_FG& g) { return num_vertices(g.m_g); }
MG_FG_TPL std::size_t num_edges(const MG_FG& g) { return num_edges(g.m_g); }
MG_FG_TPL std::size_t edge_index_bound(const MG_FG& g) { return edge_index_bound(g.m_g); }

MG_FG_TPL
std::pair<typename MG_FG::vertex_iterator, typename MG_FG::vertex_iterator> vertices(const MG_FG& g) {
  auto r = vertices(g.m_g);
  typename MG_FG::vertex_ok p{&g};
  using It = typename MG_FG::vertex_iterator;
  return {It(p, r.first, r.second), It(p, r.second, r.second)};
}

MG_FG_TPL
std::pair<typename MG_FG::edge_iterator, typename MG_FG::edge_iterator> edges(const MG_FG& g) {
  auto r = edges(g.m_g);
  typename MG_FG::edge_ok p{&g};
  using It = typename MG_FG::edge_iterator;
  return {It(p, r.first, r.second), It(p, r.second, r.second)};
}

MG_FG_TPL auto source(const typename MG_FG::edge_descriptor& e, const MG_FG& g) { return source(e, g.m_g); }
MG_FG_TPL auto target(const typename MG_FG::edge_descriptor& e, const MG_FG& g) { return target(e, g.m_g); }

MG_FG_TPL
std::pair<typename MG_FG::out_edge_iterator, typename MG_FG::out_edge_iterator> out_edges(
    typename MG_FG::vertex_descriptor v, const MG_FG& g) {
  auto r = out_edges(v, g.m_g);
  typename MG_FG::edge_ok p{&g};
  using It = typename MG_FG::out_edge_iterator;
  return {It(p, r.first, r.second), It(p, r.second, r.second)};
}

MG_FG_TPL
auto in_edges(typename MG_FG::vertex_descriptor v, const MG_FG& g) {
  auto r = in_edges(v, g.m_g);
  typename MG_FG::edge_ok p{&g};
  using It = typename MG_FG::in_edge_iterator;
  return std::pair<It, It>{It(p, r.first, r.second), It(p, r.second, r.second)};
}

MG_FG_TPL
std::size_t out_degree(typename MG_FG::vertex_descriptor v, const MG_FG& g) {
  std::size_t n = 0;
  for (auto e : make_range(out_edges(v, g))) { (void)e; ++n; }
  return n;
}

MG_FG_TPL
std::size_t in_degree(typename MG_FG::vertex_descriptor v, const MG_FG& g) {
  std::size_t n = 0;
  for (auto e : make_range(in_edges(v, g))) { (void)e; ++n; }
  return n;
}

MG_FG_TPL
std::pair<typename MG_FG::adjacency_iterator, typename MG_FG::adjacency_iterator>
adjacent_vertices(typename MG_FG::vertex_descriptor v, const MG_FG& g) {
  auto r = out_edges(v, g);
  using It = typename MG_FG::adjacency_iterator;
  return {It(r.first, &g), It(r.second, &g)};
}

MG_FG_TPL
std::pair<typename MG_FG::edge_descriptor, bool> edge(typename MG_FG::vertex_descriptor u,
                                                      typename MG_FG::vertex_descriptor v,
                                                      const MG_FG& g) {
  for (auto e : make_range(out_edges(u, g)))
    if (target(e, g) == v) return {e, true};
  return {{}, false};
}

#undef MG_FG_TPL
#undef MG_FG

}  // namespace mini_graph
