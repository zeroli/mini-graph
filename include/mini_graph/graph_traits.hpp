#pragma once
// graph_traits：图概念的“类型萃取”入口。
//
// BGL 的泛型算法从不直接依赖某个具体图类，而是通过 graph_traits<G> 取得：
//   - vertex_descriptor / edge_descriptor：顶点、边的“句柄”类型
//   - vertex_iterator / edge_iterator / out_edge_iterator / in_edge_iterator / adjacency_iterator
//   - directed_category：有向/无向/双向
//   - vertices_size_type / edges_size_type / degree_size_type
// 默认实现直接转发 G 的嵌套类型；对于第三方图类型，可以特化 graph_traits 来“接入”算法。

#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

#include "config.hpp"

namespace mini_graph {

// ---- 方向类别标签 ----
struct directed_tag {};
struct undirected_tag {};
// 双向图首先是有向图，额外提供 in_edges。
struct bidirectional_tag : directed_tag {};

// ---- 平行边类别标签 ----
struct allow_parallel_edge_tag {};
struct disallow_parallel_edge_tag {};

template <class G>
struct graph_traits {
  using vertex_descriptor = typename G::vertex_descriptor;
  using edge_descriptor = typename G::edge_descriptor;
  using directed_category = typename G::directed_category;
  using edge_parallel_category = typename G::edge_parallel_category;

  using vertex_iterator = typename G::vertex_iterator;
  using edge_iterator = typename G::edge_iterator;
  using out_edge_iterator = typename G::out_edge_iterator;
  using in_edge_iterator = typename G::in_edge_iterator;
  using adjacency_iterator = typename G::adjacency_iterator;

  using vertices_size_type = typename G::vertices_size_type;
  using edges_size_type = typename G::edges_size_type;
  using degree_size_type = typename G::degree_size_type;

  // 表示“不存在的顶点”，例如前驱映射中根节点的前驱。
  static vertex_descriptor null_vertex() { return G::null_vertex(); }
};

// const G 与 G 共享同一份 traits。
template <class G>
struct graph_traits<const G> : graph_traits<G> {};

template <class G>
constexpr bool is_directed_v =
    std::is_convertible<typename graph_traits<G>::directed_category, directed_tag>::value;

template <class G>
constexpr bool is_bidirectional_v =
    std::is_convertible<typename graph_traits<G>::directed_category, bidirectional_tag>::value;

template <class G>
constexpr bool is_directed(const G&) {
  return is_directed_v<G>;
}

template <class G>
constexpr bool is_undirected(const G&) {
  return !is_directed_v<G>;
}

// ---- 迭代器区间：让 std::pair<It,It> 能用于 range-for ----
// BGL 的遍历函数返回 std::pair<first,last>，可配合 make_range 使用：
//   for (auto v : make_range(vertices(g))) { ... }
template <class It>
struct iterator_range {
  It first, last;
  It begin() const { return first; }
  It end() const { return last; }
  bool empty() const { return first == last; }
};

template <class It>
iterator_range<It> make_range(const std::pair<It, It>& p) {
  return {p.first, p.second};
}

// ---- counting_iterator：把整数区间 [a,b) 当作迭代器序列 ----
// vecS 存储下顶点描述符就是整数，因此 vertex_iterator 就是一个计数迭代器。
template <class Int>
class counting_iterator {
 public:
  using iterator_category = std::random_access_iterator_tag;
  using value_type = Int;
  using difference_type = std::ptrdiff_t;
  using pointer = const Int*;
  using reference = Int;

  counting_iterator() = default;
  explicit counting_iterator(Int v) : v_(v) {}

  Int operator*() const { return v_; }
  Int operator[](difference_type n) const { return static_cast<Int>(v_ + n); }
  counting_iterator& operator++() { ++v_; return *this; }
  counting_iterator operator++(int) { auto t = *this; ++v_; return t; }
  counting_iterator& operator--() { --v_; return *this; }
  counting_iterator operator--(int) { auto t = *this; --v_; return t; }
  counting_iterator& operator+=(difference_type n) { v_ = static_cast<Int>(v_ + n); return *this; }
  counting_iterator& operator-=(difference_type n) { v_ = static_cast<Int>(v_ - n); return *this; }
  friend counting_iterator operator+(counting_iterator a, difference_type n) { return a += n; }
  friend counting_iterator operator-(counting_iterator a, difference_type n) { return a -= n; }
  friend difference_type operator-(counting_iterator a, counting_iterator b) {
    return static_cast<difference_type>(a.v_) - static_cast<difference_type>(b.v_);
  }
  friend bool operator==(counting_iterator a, counting_iterator b) { return a.v_ == b.v_; }
  friend bool operator!=(counting_iterator a, counting_iterator b) { return a.v_ != b.v_; }
  friend bool operator<(counting_iterator a, counting_iterator b) { return a.v_ < b.v_; }

 private:
  Int v_{};
};

// ---- adjacency_iterator：把 out_edge_iterator 投影成“邻接顶点”序列 ----
// 依赖 target(e, g)，因此对任何 IncidenceGraph 都通用。
template <class G, class OutEdgeIt>
class adjacency_iterator_adaptor {
 public:
  using vertex_descriptor = typename G::vertex_descriptor;
  using iterator_category = std::forward_iterator_tag;
  using value_type = vertex_descriptor;
  using difference_type = std::ptrdiff_t;
  using pointer = const vertex_descriptor*;
  using reference = vertex_descriptor;

  adjacency_iterator_adaptor() = default;
  adjacency_iterator_adaptor(OutEdgeIt it, const G* g) : it_(it), g_(g) {}

  vertex_descriptor operator*() const { return target(*it_, *g_); }
  adjacency_iterator_adaptor& operator++() { ++it_; return *this; }
  adjacency_iterator_adaptor operator++(int) { auto t = *this; ++it_; return t; }
  friend bool operator==(const adjacency_iterator_adaptor& a, const adjacency_iterator_adaptor& b) {
    return a.it_ == b.it_;
  }
  friend bool operator!=(const adjacency_iterator_adaptor& a, const adjacency_iterator_adaptor& b) {
    return !(a == b);
  }

 private:
  OutEdgeIt it_{};
  const G* g_ = nullptr;
};

}  // namespace mini_graph
