# 05 - 可修改优先队列与 Dijkstra

## 1. 为什么需要 d_ary_heap_indirect

Dijkstra 在找到更短路径时需要 **decrease-key**。`std::priority_queue` 做不到，只能重复入堆、出堆时跳过过期项（懒删除）。
BGL 使用“间接”可修改堆，[d_ary_heap.hpp](../include/mini_graph/d_ary_heap.hpp)：

```
data_           : vector<Vertex>       堆数组，只存顶点
dist_  (属性映射): Vertex -> 优先级     从外部读取，不复制
index_ (属性映射): Vertex -> 堆中下标   每次移动元素都同步更新
```

- `update(v)`：外部已减小 `dist[v]`，通过 `index_` 在 O(1) 找到 v，再上浮 O(log n)。
- `contains(v)`：`index[v] != npos`。
- **d 叉**：树更矮（log_d n），上浮更快；下沉每层要比较 d 个孩子但它们在内存中连续，缓存友好。
  Dijkstra 中 decrease-key 远多于 pop，因此 BGL 默认 d=4。
- 上浮/下沉使用“空洞移动”：被移动元素只在最终位置写一次，而不是反复 swap。

其接口 `push/top/pop/empty` 与 `fifo_queue` 完全相同，所以可以直接放进 BFS 骨架。

## 2. relax：最短路的原子操作

```
if combine(d[u], w(u,v)) < d[v]:  d[v] = ...; p[v] = u
```

[relax.hpp](../include/mini_graph/relax.hpp) 中 `combine` 与 `compare` 都是参数：
- `closed_plus<T>` 是“饱和加法”，`inf + x = inf`，防止 `INT_MAX + w` 溢出；
- 换成 `max`/`min` 等就能求最小瓶颈路径等变体（半环推广）。

`relax` 对无向图会尝试双向松弛（Bellman-Ford 需要）；Dijkstra 只用单向的 `relax_target`。

## 3. Dijkstra = BFS 骨架 + 可修改堆 + 内部访问者

[dijkstra_shortest_paths.hpp](../include/mini_graph/dijkstra_shortest_paths.hpp) 没有自己的主循环，而是：

```cpp
d_ary_heap_indirect<Vertex, 4, ...> Q(dist, index_in_heap);
dijkstra_bfs_visitor bv{用户访问者, Q, weight, pred, dist, ...};
breadth_first_visit(g, s, Q, bv, color);
```

内部访问者把 BFS 事件翻译为 Dijkstra 语义：

| BFS 事件 | Dijkstra 行为 |
|---|---|
| examine_edge | 检查负权，抛 `negative_edge` |
| tree_edge（目标白） | 松弛；之后 BFS 骨架 push 入堆 |
| gray_target（目标在堆中） | 松弛成功则 `Q.update(v)`（decrease-key） |
| black_target（目标已出堆） | 什么也不做 —— 非负权保证其距离已确定 |

正确性要点：堆按 dist 排序，因此 `top()` 总是当前距离最小的灰色顶点；
非负权下它的距离不会再变小，出堆即“确定”（变黑）。

## 4. 接口

- `dijkstra_shortest_paths(g, s, pred, dist, weight[, vis])`：初始化 dist=∞、pred[v]=v、dist[s]=0。
  浮点类型用 `infinity()`，整数用 `max()`。
- `dijkstra_shortest_paths_no_init(...)`：不初始化，可指定 compare/combine/zero/color，用于增量或变体。
- 访问者事件：`examine_vertex / examine_edge / edge_relaxed / edge_not_relaxed / finish_vertex`。

复杂度 O((V+E) log V)。

## 测试

[test_dijkstra.cpp](../tests/test_dijkstra.cpp)：堆的 decrease-key 与随机对拍、CLRS 示例、不可达为无穷、
访问者事件、负权抛异常、与 Floyd-Warshall 的随机对拍。
