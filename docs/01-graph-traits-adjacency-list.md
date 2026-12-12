# 01 - graph_traits 与 adjacency_list

## 目标

建立整个引擎的地基：**图概念接口** + **第一个图实现**。后续所有算法只依赖这里定义的接口。

## 1. 图概念与自由函数

BGL 把“图”拆成若干正交的概念，每个算法只要求它真正需要的那几个：

| 概念 | 必需操作 |
|------|---------|
| Graph | `graph_traits<G>::vertex_descriptor / edge_descriptor / directed_category` |
| IncidenceGraph | `out_edges(v,g)`、`out_degree(v,g)`、`source(e,g)`、`target(e,g)` |
| BidirectionalGraph | 额外的 `in_edges(v,g)`、`in_degree(v,g)` |
| AdjacencyGraph | `adjacent_vertices(v,g)` |
| VertexListGraph | `vertices(g)`、`num_vertices(g)` |
| EdgeListGraph | `edges(g)`、`num_edges(g)` |
| MutableGraph | `add_vertex`、`add_edge`、`remove_edge`、`clear_vertex` |

**为什么用自由函数而不是成员函数？**
自由函数可以通过 ADL（参数依赖查找）为任何类型“事后”补上，
例如把 `std::vector<std::list<int>>` 或第三方图库适配成 BGL 图，而无需修改那个类型。
算法内部总是写成不带命名空间限定的 `out_edges(u, g)`，由 ADL 找到正确的重载。

遍历函数返回 `std::pair<first, last>`；[graph_traits.hpp](../include/mini_graph/graph_traits.hpp)
里的 `make_range` 把它变成可用于 range-for 的区间：

```cpp
for (auto e : make_range(out_edges(u, g))) { auto v = target(e, g); }
```

## 2. graph_traits

`graph_traits<G>` 是一个“类型萃取”模板，默认转发 `G` 的嵌套类型。
算法写成：

```cpp
template <class G> void algo(const G& g) {
  using Vertex = typename graph_traits<G>::vertex_descriptor;
  ...
}
```

方向类别用 **标签类型** 表示（`directed_tag`、`undirected_tag`、`bidirectional_tag`），
`bidirectional_tag` 继承 `directed_tag`，因此可以用 `std::is_convertible` 做“是否有向”的判断，
这就是经典的 tag dispatching。

## 3. adjacency_list 的内部布局

```
m_out[v]    : vector<stored_edge{other, id}>    出边表
m_in[v]     : vector<stored_edge{other, id}>    入边表（仅 bidirectionalS）
m_edges[id] : {source, target, alive, EdgeProperty}  全局边表
m_vprops[v] : VertexProperty                    顶点捆绑属性
```

- **顶点描述符** = `std::size_t` 下标（Boost 中 `vecS` 的行为）。
- **边描述符** = `{source, target, id}`，比较只看 `id`。`id` 是全局边表的下标，
  所以它天然是稳定的 **边索引**，后续用来给“外部边属性数组”寻址（`edge_index_bound(g)` 给出上界）。
- **无向图**：一条边同时登记在两个端点的出边表中，但全局边表只有一条记录，
  所以 `edges(g)` 不重复、`g[e]` 从两端访问到的是同一份属性。
  `out_edges(v)` 返回的边，其 `source` 总是 `v`。
- **双向图**：多维护一份入边表，以空间换取 O(deg) 的 `in_edges`。
- **方向选择器**：`directedS/undirectedS/bidirectionalS` 是只包含常量和类型的空结构体，
  作为模板参数在编译期决定行为（`if constexpr`），零运行时开销。

### 删除边

删除时从相关的出/入边表中擦除，并在全局边表中把记录标记为 `alive=false`（不回收 id），
这样其他边的描述符不会失效。`edge_iterator` 会跳过已删除的记录。

`directedS` 没有入边表，因此 `clear_vertex` 只能扫描全局边表来找到指向 v 的边——
这正是 Boost 文档中 “directedS 的 clear_vertex 是 O(V+E)” 的原因。

### 不支持 remove_vertex

`vecS` 下删除顶点会让之后的所有顶点下标整体前移，导致描述符失效。教学版本直接省略。

## 4. 捆绑属性（Bundled Properties）

```cpp
struct City { std::string name; };
struct Road { double km; };
adjacency_list<undirectedS, City, Road> g;
g[v].name; g[e].km; g[graph_bundle];
```

属性直接存放在图内部（顶点属性数组 / 边记录中），通过 `operator[]` 访问。
下一个提交会把它们包装成 **属性映射**，让算法可以统一地 `get/put`。

## 测试

[test_adjacency_list.cpp](../tests/test_adjacency_list.cpp)：有向/无向/双向的基本操作、
平行边、删除边、clear_vertex、捆绑属性、从边序列构造、graph_traits 的静态检查。
