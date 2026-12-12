# 09 - adjacency_matrix：稠密图存储

[adjacency_matrix.hpp](../include/mini_graph/adjacency_matrix.hpp)

## 何时用矩阵

| 操作 | adjacency_list | adjacency_matrix |
|---|---|---|
| `edge(u,v)` | O(out_degree(u)) | **O(1)** |
| `out_edges(u)` 遍历 | O(out_degree(u)) | O(V) |
| `add_edge` | 均摊 O(1) | O(1) |
| 空间 | O(V+E) | O(V²) |
| 平行边 | 允许 | 不允许 |
| 增加顶点 | 支持 | 构造时固定 |

稠密图（E ≈ V²）或需要频繁查询“u、v 是否相邻”时（如 Floyd-Warshall、团检测）使用矩阵。

## 布局

```
present_[u*n+v] : 是否存在边
eprops_[u*n+v]  : 边属性
```

- 边描述符复用 `detail::edge_desc`，**id 就是单元格下标** `u*n+v`，因此
  `edge_index_bound(g) = n²`，外部边属性映射（`make_edge_vector_map`）无需修改即可使用。
- 无向图只使用 **上三角**：`cell(u,v)` 先把 `(u,v)` 规范化为 `u<=v`。
  于是 `(0,2)` 与 `(2,0)` 映射到同一单元格、同一 id、同一份属性；
  `edges(g)` 只遍历上三角，每条边出现一次。
- `out_edges(u)` 扫描一行，`in_edges(v)` 扫描一列；行/列共用一个 `line_iterator`，
  它在构造与 `++` 时跳过空单元格。
- 有向矩阵天然可以按列得到入边，因此 `directed_category` 为 `bidirectional_tag`。

## 接口一致性 = 算法复用

矩阵提供与 `adjacency_list` 相同的自由函数（`vertices/edges/out_edges/source/target/edge/add_edge/...`）
以及相同的 `operator[]` 捆绑属性访问。因此 **不改动一行算法代码**，BFS、Dijkstra、Kruskal、
连通分量都能直接运行在矩阵上 —— 这正是泛型编程 + 概念接口的回报。

`add_edge` 在边已存在时返回 `{已有边, false}`，这对应 BGL 中 `disallow_parallel_edge_tag` 的语义。

## 测试

[test_adjacency_matrix.cpp](../tests/test_adjacency_matrix.cpp)：有向的入/出边与度、平行边拒绝、删除；
无向对称性与属性共享；在矩阵上运行 Dijkstra、连通分量、Kruskal、BFS。
