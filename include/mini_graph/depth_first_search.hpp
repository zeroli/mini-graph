#pragma once
// 深度优先搜索（DFS）及其直接应用：拓扑排序、环检测。
//
// DFS 的价值在于“边分类”：对有向图，每条边恰好是以下之一
//   tree_edge              目标为白：进入新顶点
//   back_edge              目标为灰：指向当前递归栈上的祖先 —— 存在环
//   forward_or_cross_edge  目标为黑：已完成的顶点
// 实现使用显式栈而非递归，避免大图上的栈溢出。

#include <stdexcept>
#include <tuple>
#include <utility>
#include <vector>

#include "graph_traits.hpp"
#include "property_map.hpp"
#include "visitors.hpp"

namespace mini_graph {

template <class Visitors = std::tuple<>>
class dfs_visitor {
 public:
  dfs_visitor() = default;
  explicit dfs_visitor(Visitors v) : vis_(std::move(v)) {}

  template <class V, class G> void initialize_vertex(V u, G& g) { invoke_visitors<on_initialize_vertex>(vis_, u, g); }
  template <class V, class G> void start_vertex(V u, G& g) { invoke_visitors<on_start_vertex>(vis_, u, g); }
  template <class V, class G> void discover_vertex(V u, G& g) { invoke_visitors<on_discover_vertex>(vis_, u, g); }
  template <class E, class G> void examine_edge(E e, G& g) { invoke_visitors<on_examine_edge>(vis_, e, g); }
  template <class E, class G> void tree_edge(E e, G& g) { invoke_visitors<on_tree_edge>(vis_, e, g); }
  template <class E, class G> void back_edge(E e, G& g) { invoke_visitors<on_back_edge>(vis_, e, g); }
  template <class E, class G> void forward_or_cross_edge(E e, G& g) { invoke_visitors<on_forward_or_cross_edge>(vis_, e, g); }
  template <class E, class G> void finish_edge(E e, G& g) { invoke_visitors<on_finish_edge>(vis_, e, g); }
  template <class V, class G> void finish_vertex(V u, G& g) { invoke_visitors<on_finish_vertex>(vis_, u, g); }

 private:
  Visitors vis_;
};

using default_dfs_visitor = dfs_visitor<>;

template <class... Vs>
dfs_visitor<std::tuple<Vs...>> make_dfs_visitor(Vs... vs) {
  return dfs_visitor<std::tuple<Vs...>>(std::make_tuple(std::move(vs)...));
}

namespace detail {

// 无向图中，一条树边会从子节点“反向”再看到一次父节点。
// 判断 e 是否就是到达 u 的那条树边（按边 id 比较，可正确处理平行边）。
template <class G, class E>
bool is_parent_edge(const G&, const E& e, const E* parent) {
  if constexpr (is_directed_v<G>) {
    (void)e; (void)parent;
    return false;
  } else {
    return parent && *parent == e;
  }
}

}  // namespace detail

// 从 s 开始访问（不初始化颜色）。显式栈中保存 {顶点, 到达它的树边, 当前出边迭代器}。
template <class G, class Visitor, class ColorMap>
void depth_first_visit(const G& g, typename graph_traits<G>::vertex_descriptor s, Visitor& vis,
                       ColorMap color) {
  using Color = color_traits<typename property_traits<ColorMap>::value_type>;
  using Vertex = typename graph_traits<G>::vertex_descriptor;
  using Edge = typename graph_traits<G>::edge_descriptor;
  using OutIt = typename graph_traits<G>::out_edge_iterator;
  struct Frame {
    Vertex u;
    bool has_parent;
    Edge parent;
    OutIt it, end;
  };

  std::vector<Frame> stack;
  put(color, s, Color::gray());
  vis.discover_vertex(s, g);
  auto r = out_edges(s, g);
  stack.push_back({s, false, Edge{}, r.first, r.second});

  while (!stack.empty()) {
    Frame& f = stack.back();
    if (f.it != f.end) {
      Edge e = *f.it;
      ++f.it;
      Vertex v = target(e, g);
      vis.examine_edge(e, g);
      auto c = get(color, v);
      if (c == Color::white()) {
        vis.tree_edge(e, g);
        put(color, v, Color::gray());
        vis.discover_vertex(v, g);
        auto rv = out_edges(v, g);
        stack.push_back({v, true, e, rv.first, rv.second});  // f 可能失效，不再使用
      } else if (c == Color::gray()) {
        if (!detail::is_parent_edge(g, e, f.has_parent ? &f.parent : nullptr))
          vis.back_edge(e, g);
        vis.finish_edge(e, g);
      } else {
        vis.forward_or_cross_edge(e, g);
        vis.finish_edge(e, g);
      }
    } else {
      Vertex u = f.u;
      bool has_parent = f.has_parent;
      Edge pe = f.parent;
      stack.pop_back();
      put(color, u, Color::black());
      vis.finish_vertex(u, g);
      if (has_parent) vis.finish_edge(pe, g);
    }
  }
}

// 完整 DFS：初始化所有顶点；先从 start 出发，再从剩余白色顶点出发，得到 DFS 森林。
template <class G, class Visitor, class ColorMap>
void depth_first_search(const G& g, Visitor vis, ColorMap color,
                        typename graph_traits<G>::vertex_descriptor start) {
  using Color = color_traits<typename property_traits<ColorMap>::value_type>;
  for (auto v : make_range(vertices(g))) {
    put(color, v, Color::white());
    vis.initialize_vertex(v, g);
  }
  if (start != graph_traits<G>::null_vertex() && num_vertices(g) > 0) {
    vis.start_vertex(start, g);
    depth_first_visit(g, start, vis, color);
  }
  for (auto v : make_range(vertices(g))) {
    if (get(color, v) == Color::white()) {
      vis.start_vertex(v, g);
      depth_first_visit(g, v, vis, color);
    }
  }
}

template <class G, class Visitor, class ColorMap>
void depth_first_search(const G& g, Visitor vis, ColorMap color) {
  depth_first_search(g, vis, color, graph_traits<G>::null_vertex());
}

template <class G, class Visitor = default_dfs_visitor>
void depth_first_search(const G& g, Visitor vis = Visitor()) {
  depth_first_search(g, vis, make_vertex_vector_map<default_color_type>(g));
}

// ======================= 应用：拓扑排序 =======================

struct not_a_dag : std::invalid_argument {
  not_a_dag() : std::invalid_argument("graph is not a DAG (cycle detected)") {}
};

// 顶点按“完成时间”逆序即为拓扑序。结果以 *完成顺序* 写入 out（与 Boost 一致），
// 调用者通常用 std::back_inserter 后再 reverse，或使用 front_inserter。
namespace detail {
// 局部类不能有成员模板，因此访问者定义在命名空间作用域。
template <class OutIt>
struct topo_sort_visitor : default_dfs_visitor {
  OutIt* out;
  explicit topo_sort_visitor(OutIt* o) : out(o) {}
  template <class E, class G> void back_edge(E, G&) { throw not_a_dag(); }
  template <class V, class G> void finish_vertex(V u, G&) { *(*out)++ = u; }
};

struct cycle_detector : default_dfs_visitor {
  bool* found;
  explicit cycle_detector(bool* f) : found(f) {}
  template <class E, class G> void back_edge(E, G&) { *found = true; }
};
}  // namespace detail

template <class G, class OutIt>
void topological_sort(const G& g, OutIt out) {
  static_assert(is_directed_v<G>, "topological_sort 需要有向图");
  depth_first_search(g, detail::topo_sort_visitor<OutIt>(&out));
}

// 是否存在环。有向图：存在回边；无向图：存在非父边的回边（包括自环与平行边）。
template <class G>
bool has_cycle(const G& g) {
  bool found = false;
  depth_first_search(g, detail::cycle_detector(&found));
  return found;
}

}  // namespace mini_graph
