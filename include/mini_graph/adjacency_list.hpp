#pragma once
// adjacency_list：BGL 中最常用的通用图存储结构（邻接表）。
//
// 简化：只支持 vecS 顶点存储，顶点描述符 = std::size_t 下标。
//
// 内部布局：
//   m_out[v]   : v 的出边列表，每项 {另一端点, 边 id}
//   m_in[v]    : （仅 bidirectionalS）v 的入边列表，每项 {源点, 边 id}
//   m_edges[id]: 全局边表，保存端点、是否存活以及边属性
// 边描述符 = {source, target, id}。id 是边在全局边表中的下标，
// 因此它天然就是一个稳定的“边索引”，可用于外部边属性数组。
//
// 无向图：一条边 {u,v} 同时出现在 m_out[u] 与 m_out[v] 中，
// 但在 m_edges 中只有一条记录，所以 edges(g) 不会重复枚举。

#include <algorithm>
#include <cstddef>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>
#include <vector>

#include "graph_traits.hpp"

namespace mini_graph {

// ---- 方向选择器（selector）：以类型作为模板参数来选择图的行为 ----
struct directedS {
  using category = directed_tag;
  static constexpr bool is_directed = true;
  static constexpr bool is_bidir = false;
};
struct undirectedS {
  using category = undirected_tag;
  static constexpr bool is_directed = false;
  static constexpr bool is_bidir = false;
};
struct bidirectionalS {
  using category = bidirectional_tag;
  static constexpr bool is_directed = true;
  static constexpr bool is_bidir = true;
};

// 用于 g[graph_bundle] 访问整张图的捆绑属性。
struct graph_bundle_t {};
inline constexpr graph_bundle_t graph_bundle{};

namespace detail {

// 通用的边描述符：端点 + 唯一 id。比较只看 id。
template <class V>
struct edge_desc {
  V m_source{};
  V m_target{};
  std::size_t m_id = std::numeric_limits<std::size_t>::max();

  friend bool operator==(const edge_desc& a, const edge_desc& b) { return a.m_id == b.m_id; }
  friend bool operator!=(const edge_desc& a, const edge_desc& b) { return a.m_id != b.m_id; }
  friend bool operator<(const edge_desc& a, const edge_desc& b) { return a.m_id < b.m_id; }
  friend std::ostream& operator<<(std::ostream& os, const edge_desc& e) {
    return os << "(" << e.m_source << "," << e.m_target << ")";
  }
};

struct stored_edge {
  std::size_t other;  // 出边表中为目标点；入边表中为源点
  std::size_t id;
};

// 出边/入边迭代器：把 stored_edge 还原成完整的边描述符。
// reversed=false：fixed 为源点；reversed=true：fixed 为目标点（入边）。
class incidence_iterator {
 public:
  using edge_descriptor = edge_desc<std::size_t>;
  using iterator_category = std::forward_iterator_tag;
  using value_type = edge_descriptor;
  using difference_type = std::ptrdiff_t;
  using pointer = const edge_descriptor*;
  using reference = edge_descriptor;

  incidence_iterator() = default;
  incidence_iterator(std::vector<stored_edge>::const_iterator it, std::size_t fixed, bool reversed)
      : it_(it), fixed_(fixed), reversed_(reversed) {}

  edge_descriptor operator*() const {
    return reversed_ ? edge_descriptor{it_->other, fixed_, it_->id}
                     : edge_descriptor{fixed_, it_->other, it_->id};
  }
  incidence_iterator& operator++() { ++it_; return *this; }
  incidence_iterator operator++(int) { auto t = *this; ++it_; return t; }
  friend bool operator==(const incidence_iterator& a, const incidence_iterator& b) {
    return a.it_ == b.it_;
  }
  friend bool operator!=(const incidence_iterator& a, const incidence_iterator& b) {
    return a.it_ != b.it_;
  }

 private:
  std::vector<stored_edge>::const_iterator it_{};
  std::size_t fixed_ = 0;
  bool reversed_ = false;
};

}  // namespace detail

template <class DirectedS = directedS, class VertexProperty = no_property,
          class EdgeProperty = no_property, class GraphProperty = no_property>
class adjacency_list {
 public:
  using vertex_descriptor = std::size_t;
  using edge_descriptor = detail::edge_desc<std::size_t>;
  using directed_category = typename DirectedS::category;
  using edge_parallel_category = allow_parallel_edge_tag;
  using vertices_size_type = std::size_t;
  using edges_size_type = std::size_t;
  using degree_size_type = std::size_t;

  using vertex_property_type = VertexProperty;
  using edge_property_type = EdgeProperty;
  using graph_property_type = GraphProperty;

  using vertex_iterator = counting_iterator<std::size_t>;
  using out_edge_iterator = detail::incidence_iterator;
  using in_edge_iterator = detail::incidence_iterator;
  using adjacency_iterator = adjacency_iterator_adaptor<adjacency_list, out_edge_iterator>;

  struct edge_record {
    std::size_t source;
    std::size_t target;
    bool alive;
    EdgeProperty prop;
  };

  // 遍历全局边表并跳过已删除的边。
  class edge_iterator {
   public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = edge_descriptor;
    using difference_type = std::ptrdiff_t;
    using pointer = const edge_descriptor*;
    using reference = edge_descriptor;

    edge_iterator() = default;
    edge_iterator(const std::vector<edge_record>* recs, std::size_t i) : recs_(recs), i_(i) {
      skip();
    }
    edge_descriptor operator*() const {
      const auto& r = (*recs_)[i_];
      return {r.source, r.target, i_};
    }
    edge_iterator& operator++() { ++i_; skip(); return *this; }
    edge_iterator operator++(int) { auto t = *this; ++*this; return t; }
    friend bool operator==(const edge_iterator& a, const edge_iterator& b) { return a.i_ == b.i_; }
    friend bool operator!=(const edge_iterator& a, const edge_iterator& b) { return a.i_ != b.i_; }

   private:
    void skip() {
      while (recs_ && i_ < recs_->size() && !(*recs_)[i_].alive) ++i_;
    }
    const std::vector<edge_record>* recs_ = nullptr;
    std::size_t i_ = 0;
  };

  static constexpr bool is_directed = DirectedS::is_directed;
  static constexpr bool is_bidir = DirectedS::is_bidir;

  static vertex_descriptor null_vertex() { return std::numeric_limits<std::size_t>::max(); }

  adjacency_list() = default;
  explicit adjacency_list(std::size_t n) { resize(n); }

  // 从“边对”序列构造，例如 std::vector<std::pair<int,int>>。
  template <class EdgeIt>
  adjacency_list(EdgeIt first, EdgeIt last, std::size_t n) : adjacency_list(n) {
    for (; first != last; ++first) add_edge_impl(first->first, first->second, EdgeProperty{});
  }

  // 同时提供边属性序列。
  template <class EdgeIt, class PropIt>
  adjacency_list(EdgeIt first, EdgeIt last, PropIt pfirst, std::size_t n) : adjacency_list(n) {
    for (; first != last; ++first, ++pfirst) add_edge_impl(first->first, first->second, *pfirst);
  }

  // ---- 捆绑属性（bundled properties）访问：g[v]、g[e]、g[graph_bundle] ----
  VertexProperty& operator[](vertex_descriptor v) { return m_vprops[v]; }
  const VertexProperty& operator[](vertex_descriptor v) const { return m_vprops[v]; }
  EdgeProperty& operator[](const edge_descriptor& e) { return m_edges[e.m_id].prop; }
  const EdgeProperty& operator[](const edge_descriptor& e) const { return m_edges[e.m_id].prop; }
  GraphProperty& operator[](graph_bundle_t) { return m_gprop; }
  const GraphProperty& operator[](graph_bundle_t) const { return m_gprop; }

  // ---- 以下为内部实现，供自由函数调用 ----
  void resize(std::size_t n) {
    m_out.resize(n);
    if (is_bidir) m_in.resize(n);
    m_vprops.resize(n);
  }

  vertex_descriptor add_vertex_impl(const VertexProperty& p) {
    m_out.emplace_back();
    if (is_bidir) m_in.emplace_back();
    m_vprops.push_back(p);
    return m_out.size() - 1;
  }

  edge_descriptor add_edge_impl(std::size_t u, std::size_t v, const EdgeProperty& p) {
    // 与 Boost vecS 一致：端点越界时自动扩充顶点集合。
    std::size_t need = std::max(u, v) + 1;
    if (need > m_out.size()) resize(need);
    std::size_t id = m_edges.size();
    m_edges.push_back({u, v, true, p});
    m_out[u].push_back({v, id});
    if (is_bidir) m_in[v].push_back({u, id});
    if (!is_directed && u != v) m_out[v].push_back({u, id});
    ++m_num_edges;
    return {u, v, id};
  }

  void remove_edge_impl(const edge_descriptor& e) {
    auto& rec = m_edges[e.m_id];
    if (!rec.alive) return;
    auto erase_id = [&](std::vector<detail::stored_edge>& lst) {
      lst.erase(std::remove_if(lst.begin(), lst.end(),
                               [&](const detail::stored_edge& s) { return s.id == e.m_id; }),
                lst.end());
    };
    erase_id(m_out[rec.source]);
    if (is_bidir) erase_id(m_in[rec.target]);
    if (!is_directed) erase_id(m_out[rec.target]);
    rec.alive = false;
    --m_num_edges;
  }

  std::vector<std::vector<detail::stored_edge>> m_out;
  std::vector<std::vector<detail::stored_edge>> m_in;
  std::vector<VertexProperty> m_vprops;
  std::vector<edge_record> m_edges;
  std::size_t m_num_edges = 0;
  GraphProperty m_gprop{};
};

#define MG_ADJ_TPL template <class D, class VP, class EP, class GP>
#define MG_ADJ adjacency_list<D, VP, EP, GP>

// ======================= VertexListGraph =======================
MG_ADJ_TPL
std::size_t num_vertices(const MG_ADJ& g) { return g.m_out.size(); }

MG_ADJ_TPL
std::pair<typename MG_ADJ::vertex_iterator, typename MG_ADJ::vertex_iterator> vertices(
    const MG_ADJ& g) {
  using It = typename MG_ADJ::vertex_iterator;
  return {It(0), It(g.m_out.size())};
}

// 第 i 个顶点（vecS 下就是 i 本身）。
MG_ADJ_TPL
std::size_t vertex(std::size_t i, const MG_ADJ&) { return i; }

// ======================= EdgeListGraph =======================
MG_ADJ_TPL
std::size_t num_edges(const MG_ADJ& g) { return g.m_num_edges; }

MG_ADJ_TPL
std::pair<typename MG_ADJ::edge_iterator, typename MG_ADJ::edge_iterator> edges(const MG_ADJ& g) {
  using It = typename MG_ADJ::edge_iterator;
  return {It(&g.m_edges, 0), It(&g.m_edges, g.m_edges.size())};
}

MG_ADJ_TPL
std::size_t source(const typename MG_ADJ::edge_descriptor& e, const MG_ADJ&) { return e.m_source; }

MG_ADJ_TPL
std::size_t target(const typename MG_ADJ::edge_descriptor& e, const MG_ADJ&) { return e.m_target; }

// 边索引的上界（含已删除的边），用于为外部边属性数组分配空间。
MG_ADJ_TPL
std::size_t edge_index_bound(const MG_ADJ& g) { return g.m_edges.size(); }

// ======================= IncidenceGraph =======================
MG_ADJ_TPL
std::pair<detail::incidence_iterator, detail::incidence_iterator> out_edges(std::size_t v,
                                                                            const MG_ADJ& g) {
  const auto& lst = g.m_out[v];
  return {detail::incidence_iterator(lst.begin(), v, false),
          detail::incidence_iterator(lst.end(), v, false)};
}

MG_ADJ_TPL
std::size_t out_degree(std::size_t v, const MG_ADJ& g) { return g.m_out[v].size(); }

// ======================= BidirectionalGraph =======================
// 无向图的入边就是出边（方向是相对的）；纯有向图（directedS）不提供 in_edges。
MG_ADJ_TPL
std::pair<detail::incidence_iterator, detail::incidence_iterator> in_edges(std::size_t v,
                                                                           const MG_ADJ& g) {
  static_assert(MG_ADJ::is_bidir || !MG_ADJ::is_directed,
                "in_edges 需要 bidirectionalS 或 undirectedS");
  const auto& lst = MG_ADJ::is_bidir ? g.m_in[v] : g.m_out[v];
  return {detail::incidence_iterator(lst.begin(), v, true),
          detail::incidence_iterator(lst.end(), v, true)};
}

MG_ADJ_TPL
std::size_t in_degree(std::size_t v, const MG_ADJ& g) {
  static_assert(MG_ADJ::is_bidir || !MG_ADJ::is_directed,
                "in_degree 需要 bidirectionalS 或 undirectedS");
  return MG_ADJ::is_bidir ? g.m_in[v].size() : g.m_out[v].size();
}

MG_ADJ_TPL
std::size_t degree(std::size_t v, const MG_ADJ& g) {
  if constexpr (MG_ADJ::is_bidir) return g.m_out[v].size() + g.m_in[v].size();
  else return g.m_out[v].size();
}

// ======================= AdjacencyGraph =======================
MG_ADJ_TPL
std::pair<typename MG_ADJ::adjacency_iterator, typename MG_ADJ::adjacency_iterator>
adjacent_vertices(std::size_t v, const MG_ADJ& g) {
  using It = typename MG_ADJ::adjacency_iterator;
  auto r = out_edges(v, g);
  return {It(r.first, &g), It(r.second, &g)};
}

// 查询 u->v 的边（线性扫描 u 的出边表）。
MG_ADJ_TPL
std::pair<typename MG_ADJ::edge_descriptor, bool> edge(std::size_t u, std::size_t v,
                                                       const MG_ADJ& g) {
  for (const auto& s : g.m_out[u])
    if (s.other == v) return {{u, v, s.id}, true};
  return {{}, false};
}

// ======================= MutableGraph =======================
MG_ADJ_TPL
std::size_t add_vertex(MG_ADJ& g) { return g.add_vertex_impl(VP{}); }

MG_ADJ_TPL
std::size_t add_vertex(const VP& p, MG_ADJ& g) { return g.add_vertex_impl(p); }

// 返回 {边, 是否插入成功}。允许平行边，因此总是成功。
MG_ADJ_TPL
std::pair<typename MG_ADJ::edge_descriptor, bool> add_edge(std::size_t u, std::size_t v,
                                                           MG_ADJ& g) {
  return {g.add_edge_impl(u, v, EP{}), true};
}

MG_ADJ_TPL
std::pair<typename MG_ADJ::edge_descriptor, bool> add_edge(std::size_t u, std::size_t v,
                                                           const EP& p, MG_ADJ& g) {
  return {g.add_edge_impl(u, v, p), true};
}

MG_ADJ_TPL
void remove_edge(const typename MG_ADJ::edge_descriptor& e, MG_ADJ& g) { g.remove_edge_impl(e); }

// 删除 u 与 v 之间的所有边。
MG_ADJ_TPL
void remove_edge(std::size_t u, std::size_t v, MG_ADJ& g) {
  std::vector<typename MG_ADJ::edge_descriptor> victims;
  for (const auto& s : g.m_out[u])
    if (s.other == v) victims.push_back({u, v, s.id});
  for (const auto& e : victims) g.remove_edge_impl(e);
}

// 删除与 v 关联的所有边（顶点本身保留）。
MG_ADJ_TPL
void clear_vertex(std::size_t v, MG_ADJ& g) {
  std::vector<typename MG_ADJ::edge_descriptor> victims;
  for (const auto& s : g.m_out[v]) victims.push_back({v, s.other, s.id});
  if constexpr (MG_ADJ::is_bidir)
    for (const auto& s : g.m_in[v]) victims.push_back({s.other, v, s.id});
  if constexpr (MG_ADJ::is_directed && !MG_ADJ::is_bidir) {
    // directedS 没有入边表，只能扫描全局边表找到指向 v 的边。
    for (std::size_t id = 0; id < g.m_edges.size(); ++id) {
      const auto& r = g.m_edges[id];
      if (r.alive && r.target == v) victims.push_back({r.source, v, id});
    }
  }
  for (const auto& e : victims) g.remove_edge_impl(e);
}

#undef MG_ADJ_TPL
#undef MG_ADJ

}  // namespace mini_graph
