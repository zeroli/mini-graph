#pragma once
// compressed_sparse_row_graph（CSR）：只读、紧凑、缓存友好的有向图。
//
//   m_rowstart[u] .. m_rowstart[u+1]  是 u 的出边在 m_column 中的区间
//   m_column[i]                       是第 i 条边的目标点
//   m_eprops[i]                       是第 i 条边的属性
// 边 id 就是它在 m_column 中的下标。整张图只有 3 个连续数组，没有任何指针追逐，
// 是现代图计算引擎（GraphBLAS、GAP、Galois……）最常用的底层格式。
//
// 构造：对输入边做一次计数排序（counting sort）——O(V+E)，且是稳定的。

#include <cstddef>
#include <iterator>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#include "adjacency_list.hpp"  // 复用 edge_desc、graph_bundle、no_property
#include "graph_traits.hpp"

namespace mini_graph {

// 标签：输入边未排序。
struct edges_are_unsorted_t {};
inline constexpr edges_are_unsorted_t edges_are_unsorted{};

template <class VertexProperty = no_property, class EdgeProperty = no_property,
          class GraphProperty = no_property>
class compressed_sparse_row_graph {
 public:
  using vertex_descriptor = std::size_t;
  using edge_descriptor = detail::edge_desc<std::size_t>;
  using directed_category = directed_tag;
  using edge_parallel_category = allow_parallel_edge_tag;
  using vertices_size_type = std::size_t;
  using edges_size_type = std::size_t;
  using degree_size_type = std::size_t;
  using vertex_property_type = VertexProperty;
  using edge_property_type = EdgeProperty;
  using graph_property_type = GraphProperty;

  // 出边迭代器：源点固定，id 递增。
  class out_edge_iterator {
   public:
    using iterator_category = std::random_access_iterator_tag;
    using value_type = edge_descriptor;
    using difference_type = std::ptrdiff_t;
    using pointer = const edge_descriptor*;
    using reference = edge_descriptor;

    out_edge_iterator() = default;
    out_edge_iterator(const std::vector<std::size_t>* col, std::size_t src, std::size_t i)
        : col_(col), src_(src), i_(i) {}
    edge_descriptor operator*() const { return {src_, (*col_)[i_], i_}; }
    out_edge_iterator& operator++() { ++i_; return *this; }
    out_edge_iterator operator++(int) { auto t = *this; ++i_; return t; }
    friend bool operator==(const out_edge_iterator& a, const out_edge_iterator& b) { return a.i_ == b.i_; }
    friend bool operator!=(const out_edge_iterator& a, const out_edge_iterator& b) { return a.i_ != b.i_; }
    friend difference_type operator-(const out_edge_iterator& a, const out_edge_iterator& b) {
      return difference_type(a.i_) - difference_type(b.i_);
    }

   private:
    const std::vector<std::size_t>* col_ = nullptr;
    std::size_t src_ = 0, i_ = 0;
  };

  // 全图边迭代器：按 id 递增；源点随着越过 rowstart 边界而递增。
  class edge_iterator {
   public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = edge_descriptor;
    using difference_type = std::ptrdiff_t;
    using pointer = const edge_descriptor*;
    using reference = edge_descriptor;

    edge_iterator() = default;
    edge_iterator(const compressed_sparse_row_graph* g, std::size_t i) : g_(g), i_(i) { sync(); }
    edge_descriptor operator*() const { return {src_, g_->m_column[i_], i_}; }
    edge_iterator& operator++() { ++i_; sync(); return *this; }
    edge_iterator operator++(int) { auto t = *this; ++*this; return t; }
    friend bool operator==(const edge_iterator& a, const edge_iterator& b) { return a.i_ == b.i_; }
    friend bool operator!=(const edge_iterator& a, const edge_iterator& b) { return a.i_ != b.i_; }

   private:
    void sync() {
      while (src_ + 1 < g_->m_rowstart.size() && g_->m_rowstart[src_ + 1] <= i_) ++src_;
    }
    const compressed_sparse_row_graph* g_ = nullptr;
    std::size_t i_ = 0, src_ = 0;
  };

  using vertex_iterator = counting_iterator<std::size_t>;
  using in_edge_iterator = void;  // CSR 只存出边
  using adjacency_iterator = adjacency_iterator_adaptor<compressed_sparse_row_graph, out_edge_iterator>;

  static vertex_descriptor null_vertex() { return std::numeric_limits<std::size_t>::max(); }

  compressed_sparse_row_graph() : m_rowstart(1, 0) {}

  // 从未排序的 (u,v) 边序列构造。
  template <class EdgeIt>
  compressed_sparse_row_graph(edges_are_unsorted_t, EdgeIt first, EdgeIt last, std::size_t n) {
    build(first, last, static_cast<const EdgeProperty*>(nullptr), n);
  }

  // 同时提供边属性（与边一一对应）。
  template <class EdgeIt, class PropIt>
  compressed_sparse_row_graph(edges_are_unsorted_t, EdgeIt first, EdgeIt last, PropIt props,
                              std::size_t n) {
    build(first, last, props, n);
  }

  VertexProperty& operator[](vertex_descriptor v) { return m_vprops[v]; }
  const VertexProperty& operator[](vertex_descriptor v) const { return m_vprops[v]; }
  EdgeProperty& operator[](const edge_descriptor& e) { return m_eprops[e.m_id]; }
  const EdgeProperty& operator[](const edge_descriptor& e) const { return m_eprops[e.m_id]; }
  GraphProperty& operator[](graph_bundle_t) { return m_gprop; }
  const GraphProperty& operator[](graph_bundle_t) const { return m_gprop; }

  std::vector<std::size_t> m_rowstart;  // 大小 V+1
  std::vector<std::size_t> m_column;    // 大小 E
  std::vector<EdgeProperty> m_eprops;   // 大小 E
  std::vector<VertexProperty> m_vprops; // 大小 V
  GraphProperty m_gprop{};

 private:
  // 计数排序：1) 统计每个源点的出度；2) 前缀和得到 rowstart；3) 按源点把边放入槽位。
  template <class EdgeIt, class PropIt>
  void build(EdgeIt first, EdgeIt last, PropIt props, std::size_t n) {
    std::vector<std::pair<std::size_t, std::size_t>> es;
    for (; first != last; ++first) es.emplace_back(first->first, first->second);
    m_rowstart.assign(n + 1, 0);
    for (auto& e : es) ++m_rowstart[e.first + 1];
    for (std::size_t i = 0; i < n; ++i) m_rowstart[i + 1] += m_rowstart[i];
    m_column.resize(es.size());
    m_eprops.resize(es.size());
    m_vprops.resize(n);
    std::vector<std::size_t> pos(m_rowstart.begin(), m_rowstart.end() - 1);
    for (std::size_t k = 0; k < es.size(); ++k) {
      std::size_t slot = pos[es[k].first]++;
      m_column[slot] = es[k].second;
      if constexpr (!std::is_pointer<PropIt>::value) {
        m_eprops[slot] = *props;
        ++props;
      } else if (props) {
        m_eprops[slot] = props[k];
      }
    }
  }
};

#define MG_CSR_TPL template <class VP, class EP, class GP>
#define MG_CSR compressed_sparse_row_graph<VP, EP, GP>

MG_CSR_TPL std::size_t num_vertices(const MG_CSR& g) { return g.m_rowstart.size() - 1; }
MG_CSR_TPL std::size_t num_edges(const MG_CSR& g) { return g.m_column.size(); }
MG_CSR_TPL std::size_t vertex(std::size_t i, const MG_CSR&) { return i; }
MG_CSR_TPL std::size_t edge_index_bound(const MG_CSR& g) { return g.m_column.size(); }

MG_CSR_TPL
std::pair<typename MG_CSR::vertex_iterator, typename MG_CSR::vertex_iterator> vertices(
    const MG_CSR& g) {
  using It = typename MG_CSR::vertex_iterator;
  return {It(0), It(num_vertices(g))};
}

MG_CSR_TPL
std::pair<typename MG_CSR::edge_iterator, typename MG_CSR::edge_iterator> edges(const MG_CSR& g) {
  using It = typename MG_CSR::edge_iterator;
  return {It(&g, 0), It(&g, g.m_column.size())};
}

MG_CSR_TPL
std::size_t source(const typename MG_CSR::edge_descriptor& e, const MG_CSR&) { return e.m_source; }
MG_CSR_TPL
std::size_t target(const typename MG_CSR::edge_descriptor& e, const MG_CSR&) { return e.m_target; }

MG_CSR_TPL
std::pair<typename MG_CSR::out_edge_iterator, typename MG_CSR::out_edge_iterator> out_edges(
    std::size_t u, const MG_CSR& g) {
  using It = typename MG_CSR::out_edge_iterator;
  return {It(&g.m_column, u, g.m_rowstart[u]), It(&g.m_column, u, g.m_rowstart[u + 1])};
}

MG_CSR_TPL
std::size_t out_degree(std::size_t u, const MG_CSR& g) {
  return g.m_rowstart[u + 1] - g.m_rowstart[u];
}

MG_CSR_TPL
std::pair<typename MG_CSR::adjacency_iterator, typename MG_CSR::adjacency_iterator>
adjacent_vertices(std::size_t u, const MG_CSR& g) {
  using It = typename MG_CSR::adjacency_iterator;
  auto r = out_edges(u, g);
  return {It(r.first, &g), It(r.second, &g)};
}

// 若构造时邻接段已按目标排序可二分；这里保持稳定顺序，线性扫描。
MG_CSR_TPL
std::pair<typename MG_CSR::edge_descriptor, bool> edge(std::size_t u, std::size_t v,
                                                       const MG_CSR& g) {
  for (std::size_t i = g.m_rowstart[u]; i < g.m_rowstart[u + 1]; ++i)
    if (g.m_column[i] == v) return {{u, v, i}, true};
  return {{}, false};
}

#undef MG_CSR_TPL
#undef MG_CSR

}  // namespace mini_graph
