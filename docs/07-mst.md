# 07 - 并查集与最小生成树（Kruskal、Prim）

## 并查集

[disjoint_sets.hpp](../include/mini_graph/disjoint_sets.hpp)

- **按秩合并**：秩是树高的上界，矮树挂到高树下，树高保持 O(log n)。
- **路径压缩**：`find_set` 先找根，再把路径上的每个节点直接指向根（迭代两遍，不用递归）。
- 两者结合后均摊 O(α(n))。
- `disjoint_sets<RankMap, ParentMap>` 与 BGL 一致，rank/parent 都是属性映射；
  `disjoint_sets_with_storage` 是元素为 `0..n-1` 的便捷版本。

`union_set` 返回是否真的合并了两个集合，Kruskal 直接用它判断“加入这条边是否成环”。

## Kruskal：边视角的贪心

```
边按权重排序（stable_sort，结果确定）
for e in 排序后的边:
  if union_set(source(e), target(e)): 输出 e
```

只需 EdgeListGraph。复杂度 O(E log E)，瓶颈在排序。非连通图自然得到最小生成森林。

## Prim：Dijkstra 的一个“变体参数”

Prim 每次从堆中取出离 **当前树** 最近的顶点。和 Dijkstra 唯一的差别是候选距离：

| | `combine(d[u], w(u,v))` |
|---|---|
| Dijkstra | `d[u] + w` —— 到源点的路径长度 |
| Prim | `w` —— 到树的连接边权 |

因此 [minimum_spanning_tree.hpp](../include/mini_graph/minimum_spanning_tree.hpp) 中的 Prim
只是以 `prim_combine` 调用 05 的 `dijkstra_shortest_paths_no_init`，**完全没有自己的主循环**。
这是本项目中最能体现 “算法 = 骨架 + 参数” 的例子：

```
BFS        = breadth_first_visit + FIFO 队列
Dijkstra   = breadth_first_visit + 可修改堆 + (+, <)
Prim       = breadth_first_visit + 可修改堆 + (取右值, <)
```

几个细节：
- 已出堆的顶点不会被改写：骨架只在白/灰目标上松弛，且灰色目标必须仍在堆中
  （自环 `u-u` 检查时 u 是灰色但已出堆，曾导致越界，见 dijkstra 中的 `Q.contains` 判断）。
  所以 Prim 的“不单调 combine”是安全的。
- Prim 允许负权：传入的 `zero` 为 `lowest()`，Dijkstra 的负权检查 `combine(zero,w) < zero` 永不触发。
- 结果是 `pred`（父节点）与 `dist`（连接边权），根与不可达点的 `pred` 等于自身。

## 测试

[test_mst.cpp](../tests/test_mst.cpp)：并查集基本操作、CLRS 示例（总权 37）、不同根、负权、
Kruskal 与 Prim 在随机图上总权一致、生成森林。
