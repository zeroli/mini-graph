# 06 - Bellman-Ford 与 DAG 最短路

## 统一视角：最短路 = 松弛顺序

| 算法 | 松弛顺序 | 前提 | 复杂度 |
|---|---|---|---|
| Dijkstra | 按距离从小到大（堆） | 非负权 | O((V+E) log V) |
| Bellman-Ford | 所有边，重复 V-1 轮 | 无负环 | O(VE) |
| DAG 最短路 | 拓扑序，一轮 | 无环 | O(V+E) |

三个算法都只调用 05 中的 `relax`，差别只在“以什么顺序松弛哪些边”。

## Bellman-Ford

[bellman_ford_shortest_paths.hpp](../include/mini_graph/bellman_ford_shortest_paths.hpp)

- 任一最短路最多 V-1 条边，因此 V-1 轮全边松弛后距离必然正确。
- **提前退出**：某一轮没有任何松弛成功就说明已收敛。
- **负环检测**：收敛后若仍有边可以松弛，说明存在从源点可达的负环，返回 `false`。
- 不可达的负环不影响结果：两端点都是 ∞，`closed_plus` 保证 `∞ + w = ∞`，不会被“松弛”。
  这正是饱和加法的意义——对整数直接 `INT_MAX + (-5)` 会得到错误的有限值。
- 只需要 EdgeListGraph 概念（`edges(g)`），不需要 out_edges。
- 两个入口：`bellman_ford_shortest_paths_no_init(g, N, ...)` 不初始化、最多 N 轮
  （Boost 中是同名重载，但本库顶点描述符为 `size_t`，与“源点”重载签名相同，因此改名）；
  `bellman_ford_shortest_paths(g, s, ...)` 给出源点并自动初始化。

无向图上，负权边本身就构成负环（u→v→u），`relax` 对无向边双向尝试，因此会被检测出来。

## DAG 最短路

1. `topological_sort` 得到拓扑序（复用 04）；
2. 按拓扑序处理每个顶点，松弛其出边。

当处理 u 时，所有指向 u 的边的源点都已处理完，`d[u]` 已经最终确定，所以一轮足够。
允许负权；把 `compare` 换成 `>` 就是 **关键路径（最长路径）** 算法。

## 测试

[test_bellman_ford.cpp](../tests/test_bellman_ford.cpp)：CLRS 负权示例、负环检测、不可达负环、DAG 负权最短路。
