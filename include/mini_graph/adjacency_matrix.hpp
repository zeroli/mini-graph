#pragma once
// adjacency_matrix：稠密图存储，V×V 矩阵。
//
//   - edge(u,v) 为 O(1)（邻接表为 O(deg)）
//   - out_edges(u) 为 O(V)：需要扫描整行
//   - 空间 O(V²)，不支持平行边，顶点数在构造时固定
//
// 关键点：它提供与 adjacency_list 完全相同的自由函数接口，
// 因此 BFS/DFS/Dijkstra/Prim/... 等所有算法无需任何修改即可运行在矩阵上。

#include <cstddef>
#include <iterator>
#include <limits>
#include <utility>
#include <vector>

#include "adjacency_list.hpp"  // 复用方向选择器、edge_desc、graph_bundle
#include "graph_traits.hpp"

namespace mini_graph {

template <class DirectedS = directedS, class VertexProperty = no_property,
          class EdgeProperty = no_property, class GraphProperty = no_property>
class adjacency_matrix {
 public:
  static_assert(!DirectedS::is_bidir, "adjacency_matrix 的 directedS 已天然支持 in_edges");

  using vertex_descriptor = std::size_t;
  using edge_descriptor = detail::edge_desc<std::size_t>;
  // 有向矩阵可以按列扫描得到入边，因此视为双向图。
  using directed_category =
      std::conditional_t<DirectedS::is_directed, bidirectional_tag, undirected_tag>;
  using edge_parallel_category = disallow_parallel_edge_tag;
  using vertices_size_type = std::size_t;
  using edges_size_type = std::size_t;
  using degree_size_type = std::size_t;
  using vertex_property_type = VertexProperty;
  using edge_property_type = EdgeProperty;
  using graph_property_type = GraphProperty;

  static constexpr bool is_directed = DirectedS::is_directed;

  // 单元格 (u,v) 在存储中的下标；无向图只使用上三角（含对角线）。
  std::size_t cell(std::size_t u, std::size_t v) const {
    if (!is_directed && u > v) std::swap(u, v);
    return u * n_ + v;
  }

  // 扫描一行（出边）或一列（入边），跳过不存在的单元格。
  class line_iterator {
   public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = edge_descriptor;
    using difference_type = std::ptrdiff_t;
    using pointer = const edge_descriptor*;
    using reference = edge_descriptor;

    line_iterator() = default;
    line_iterator(const adjacency_matrix* g, std::size_t fixed, std::size_t k, bool column)
        : g_(g), fixed_(fixed), k_(k), column_(column) {
      skip();
    }
    edge_descriptor operator*() const {
      std::size_t s = column_ ? k_ : fixed_, t = column_ ? fixed_ : k_;
      return {s, t, g_->cell(s, t)};
    }
    line_iterator& operator++() { ++k_; skip(); return *this; }
    line_iterator operator++(int) { auto t = *this; ++*this; return t; }
    friend bool operator==(const line_iterator& a, const line_iterator& b) { return a.k_ == b.k_; }
    friend bool operator!=(const line_iterator& a, const line_iterator& b) { return a.k_ != b.k_; }

   private:
    void skip() {
      while (k_ < g_->n_) {
        std::size_t s = column_ ? k_ : fixed_, t = column_ ? fixed_ : k_;
        if (g_->present_[g_->cell(s, t)]) break;
        ++k_;
      }
    }
    const adjacency_matrix* g_ = nullptr;
    std::size_t fixed_ = 0, k_ = 0;
    bool column_ = false;
  };

  // 遍历整个矩阵；无向图只看上三角，保证每条边只出现一次。
  class edge_iterator {
   public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = edge_descriptor;
    using difference_type = std::ptrdiff_t;
    using pointer = const edge_descriptor*;
    using reference = edge_descriptor;

    edge_iterator() = default;
    edge_iterator(const adjacency_matrix* g, std::size_t i) : g_(g), i_(i) { skip(); }
    edge_descriptor operator*() const { return {i_ / g_->n_, i_ % g_->n_, i_}; }
    edge_iterator& operator++() { ++i_; skip(); return *this; }
    edge_iterator operator++(int) { auto t = *this; ++*this; return t; }
    friend bool operator==(const edge_iterator& a, const edge_iterator& b) { return a.i_ == b.i_; }
    friend bool operator!=(const edge_iterator& a, const edge_iterator& b) { return a.i_ != b.i_; }

   private:
    void skip() {
      const std::size_t total = g_->n_ * g_->n_;
      while (i_ < total) {
        bool upper = is_directed || i_ / g_->n_ <= i_ % g_->n_;
        if (upper && g_->present_[i_]) break;
        ++i_;
      }
    }
    const adjacency_matrix* g_ = nullptr;
    std::size_t i_ = 0;
  };

  using vertex_iterator = counting_iterator<std::size_t>;
  using out_edge_iterator = line_iterator;
  using in_edge_iterator = line_iterator;
  using adjacency_iterator = adjacency_iterator_adaptor<adjacency_matrix, out_edge_iterator>;

  static vertex_descriptor null_vertex() { return std::numeric_limits<std::size_t>::max(); }

  explicit adjacency_matrix(std::size_t n = 0)
      : n_(n), present_(n * n, 0), eprops_(n * n), vprops_(n) {}

  VertexProperty& operator[](vertex_descriptor v) { return vprops_[v]; }
  const VertexProperty& operator[](vertex_descriptor v) const { return vprops_[v]; }
  EdgeProperty& operator[](const edge_descriptor& e) { return eprops_[e.m_id]; }
  const EdgeProperty& operator[](const edge_descriptor& e) const { return eprops_[e.m_id]; }
  GraphProperty& operator[](graph_bundle_t) { return gprop_; }
  const GraphProperty& operator[](graph_bundle_t) const { return gprop_; }

  std::size_t n_;
  std::vector<char> present_;
  std::vector<EdgeProperty> eprops_;
  std::vector<VertexProperty> vprops_;
  std::size_t num_edges_ = 0;
  GraphProperty gprop_{};
};

#define MG_MAT_TPL template <class D, class VP, class EP, class GP>
#define MG_MAT adjacency_matrix<D, VP, EP, GP>

MG_MAT_TPL std::size_t num_vertices(const MG_MAT& g) { return g.n_; }
MG_MAT_TPL std::size_t num_edges(const MG_MAT& g) { return g.num_edges_; }
MG_MAT_TPL std::size_t vertex(std::size_t i, const MG_MAT&) { return i; }
MG_MAT_TPL std::size_t edge_index_bound(const MG_MAT& g) { return g.n_ * g.n_; }

MG_MAT_TPL
std::pair<typename MG_MAT::vertex_iterator, typename MG_MAT::vertex_iterator> vertices(
    const MG_MAT& g) {
  using It = typename MG_MAT::vertex_iterator;
  return {It(0), It(g.n_)};
}

MG_MAT_TPL
std::pair<typename MG_MAT::edge_iterator, typename MG_MAT::edge_iterator> edges(const MG_MAT& g) {
  using It = typename MG_MAT::edge_iterator;
  return {It(&g, 0), It(&g, g.n_ * g.n_)};
}

MG_MAT_TPL
std::size_t source(const typename MG_MAT::edge_descriptor& e, const MG_MAT&) { return e.m_source; }
MG_MAT_TPL
std::size_t target(const typename MG_MAT::edge_descriptor& e, const MG_MAT&) { return e.m_target; }

MG_MAT_TPL
std::pair<typename MG_MAT::out_edge_iterator, typename MG_MAT::out_edge_iterator> out_edges(
    std::size_t u, const MG_MAT& g) {
  using It = typename MG_MAT::out_edge_iterator;
  return {It(&g, u, 0, false), It(&g, u, g.n_, false)};
}

MG_MAT_TPL
std::pair<typename MG_MAT::in_edge_iterator, typename MG_MAT::in_edge_iterator> in_edges(
    std::size_t v, const MG_MAT& g) {
  using It = typename MG_MAT::in_edge_iterator;
  return {It(&g, v, 0, true), It(&g, v, g.n_, true)};
}

MG_MAT_TPL
std::size_t out_degree(std::size_t u, const MG_MAT& g) {
  std::size_t d = 0;
  for (std::size_t v = 0; v < g.n_; ++v) d += g.present_[g.cell(u, v)] ? 1 : 0;
  return d;
}

MG_MAT_TPL
std::size_t in_degree(std::size_t v, const MG_MAT& g) {
  std::size_t d = 0;
  for (std::size_t u = 0; u < g.n_; ++u) d += g.present_[g.cell(u, v)] ? 1 : 0;
  return d;
}

MG_MAT_TPL
std::size_t degree(std::size_t v, const MG_MAT& g) {
  if constexpr (MG_MAT::is_directed) return out_degree(v, g) + in_degree(v, g);
  else return out_degree(v, g);
}

MG_MAT_TPL
std::pair<typename MG_MAT::adjacency_iterator, typename MG_MAT::adjacency_iterator>
adjacent_vertices(std::size_t u, const MG_MAT& g) {
  using It = typename MG_MAT::adjacency_iterator;
  auto r = out_edges(u, g);
  return {It(r.first, &g), It(r.second, &g)};
}

// O(1) 查询 —— 这是使用矩阵的主要理由。
MG_MAT_TPL
std::pair<typename MG_MAT::edge_descriptor, bool> edge(std::size_t u, std::size_t v,
                                                       const MG_MAT& g) {
  std::size_t c = g.cell(u, v);
  if (!g.present_[c]) return {{}, false};
  return {{u, v, c}, true};
}

// 不允许平行边：已存在时返回 {已有的边, false}。
MG_MAT_TPL
std::pair<typename MG_MAT::edge_descriptor, bool> add_edge(std::size_t u, std::size_t v,
                                                           const EP& p, MG_MAT& g) {
  std::size_t c = g.cell(u, v);
  if (g.present_[c]) return {{u, v, c}, false};
  g.present_[c] = 1;
  g.eprops_[c] = p;
  ++g.num_edges_;
  return {{u, v, c}, true};
}

MG_MAT_TPL
std::pair<typename MG_MAT::edge_descriptor, bool> add_edge(std::size_t u, std::size_t v,
                                                           MG_MAT& g) {
  return add_edge(u, v, EP{}, g);
}

MG_MAT_TPL
void remove_edge(std::size_t u, std::size_t v, MG_MAT& g) {
  std::size_t c = g.cell(u, v);
  if (!g.present_[c]) return;
  g.present_[c] = 0;
  g.eprops_[c] = EP{};
  --g.num_edges_;
}

MG_MAT_TPL
void remove_edge(const typename MG_MAT::edge_descriptor& e, MG_MAT& g) {
  remove_edge(e.m_source, e.m_target, g);
}

MG_MAT_TPL
void clear_vertex(std::size_t v, MG_MAT& g) {
  for (std::size_t k = 0; k < g.n_; ++k) {
    remove_edge(v, k, g);
    remove_edge(k, v, g);
  }
}

#undef MG_MAT_TPL
#undef MG_MAT

}  // namespace mini_graph
