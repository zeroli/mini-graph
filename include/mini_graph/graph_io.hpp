#pragma once
// 图的输入输出：
//   write_graphviz —— 输出 DOT 格式，可用 `dot -Tpng` 渲染；
//   write_edge_list / read_edge_list —— 简单文本格式：
//       第一行  n m
//       之后 m 行  u v [w]
//
// 标签写出器（label writer）是可调用对象 f(ostream&, key)，输出形如 `[label="..."]` 的属性，
// 这与 BGL 的 make_label_writer 思路一致：I/O 代码不关心属性存储方式。

#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

#include "graph_traits.hpp"
#include "property_map.hpp"

namespace mini_graph {

struct default_writer {
  template <class K>
  void operator()(std::ostream&, const K&) const {}
};

// 将属性映射 pm 的值写为 label 属性。
template <class PMap>
struct label_writer {
  PMap pm;
  template <class K>
  void operator()(std::ostream& os, const K& k) const {
    os << " [label=\"" << get(pm, k) << "\"]";
  }
};

template <class PMap>
label_writer<PMap> make_label_writer(PMap pm) {
  return label_writer<PMap>{pm};
}

namespace detail {
template <class G>
constexpr bool is_directed_graph() {
  return std::is_convertible<typename graph_traits<G>::directed_category, directed_tag>::value;
}
}  // namespace detail

template <class G, class VW, class EW>
void write_graphviz(std::ostream& os, const G& g, VW vw, EW ew) {
  constexpr bool directed = detail::is_directed_graph<G>();
  const char* arrow = directed ? " -> " : " -- ";
  os << (directed ? "digraph" : "graph") << " G {\n";
  for (auto v : make_range(vertices(g))) {
    os << "  " << v;
    vw(os, v);
    os << ";\n";
  }
  for (auto e : make_range(edges(g))) {
    os << "  " << source(e, g) << arrow << target(e, g);
    ew(os, e);
    os << ";\n";
  }
  os << "}\n";
}

template <class G, class VW>
void write_graphviz(std::ostream& os, const G& g, VW vw) {
  write_graphviz(os, g, vw, default_writer());
}

template <class G>
void write_graphviz(std::ostream& os, const G& g) {
  write_graphviz(os, g, default_writer(), default_writer());
}

// 不带权重。
template <class G>
void write_edge_list(std::ostream& os, const G& g) {
  os << num_vertices(g) << ' ' << num_edges(g) << '\n';
  for (auto e : make_range(edges(g))) os << source(e, g) << ' ' << target(e, g) << '\n';
}

// 带权重：weight 为边属性映射。
template <class G, class WeightMap>
void write_edge_list(std::ostream& os, const G& g, WeightMap weight) {
  os << num_vertices(g) << ' ' << num_edges(g) << '\n';
  for (auto e : make_range(edges(g)))
    os << source(e, g) << ' ' << target(e, g) << ' ' << get(weight, e) << '\n';
}

// 读入为原始数据，由调用者决定构造哪种图（adjacency_list / CSR / matrix 都可以）。
template <class W = double>
struct edge_list_data {
  std::size_t n = 0;
  std::vector<std::pair<std::size_t, std::size_t>> edges;
  std::vector<W> weights;  // 无权格式时为空
};

// with_weight=true 时每行必须有第三列。格式错误或顶点越界抛 std::runtime_error。
template <class W = double>
edge_list_data<W> read_edge_list(std::istream& is, bool with_weight = false) {
  edge_list_data<W> d;
  std::size_t m = 0;
  if (!(is >> d.n >> m)) throw std::runtime_error("edge list: bad header");
  d.edges.reserve(m);
  for (std::size_t i = 0; i < m; ++i) {
    std::size_t u, v;
    if (!(is >> u >> v)) throw std::runtime_error("edge list: truncated at edge " + std::to_string(i));
    if (u >= d.n || v >= d.n) throw std::runtime_error("edge list: vertex out of range");
    d.edges.emplace_back(u, v);
    if (with_weight) {
      W w;
      if (!(is >> w)) throw std::runtime_error("edge list: missing weight");
      d.weights.push_back(w);
    }
  }
  return d;
}

}  // namespace mini_graph
