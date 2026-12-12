# 13 - A* 搜索

[astar_search.hpp](../include/mini_graph/astar_search.hpp)

## 从 Dijkstra 到 A*

Dijkstra 按 `g(v)`（已知的起点距离）从小到大扩展，向所有方向均匀扩散。
A* 引入启发式 `h(v)`，估计 v 到目标的剩余距离，按

```
f(v) = g(v) + h(v)
```

扩展，于是搜索被“拉向”目标。`h ≡ 0` 时 A* 退化为 Dijkstra。

| h 的性质 | 含义 | 结果 |
|---|---|---|
| 可采纳 | `h(v) ≤ 真实剩余距离` | 结果最优 |
| 一致 | `h(u) ≤ w(u,v) + h(v)` | 每个顶点只出堆一次（与 Dijkstra 相同） |

网格上的曼哈顿距离（边权 ≥ 1）既可采纳又一致。

## 实现：仍然是 BFS 骨架

与 Dijkstra（05）几乎相同，区别只有两点：

1. 堆按 **cost 映射**（f 值）排序，而不是按 dist；
2. 松弛成功后额外写入 `cost[v] = dist[v] + h(v)`。

| BFS 事件 | A* 行为 |
|---|---|
| tree_edge（白） | 松弛并计算 f，随后骨架 push |
| gray_target（在堆中） | 松弛成功则 `Q.update(v)` |
| black_target（已关闭） | 松弛成功则 **重新打开**：涂灰并重新 push |

最后一行处理 **不一致** 的启发式：一个已关闭顶点之后可能找到更短路径，必须重新入堆，
否则结果不再最优（见测试 `InconsistentHeuristicStillOptimal`）。Dijkstra 不需要这一步，
因为非负权保证已出堆顶点的距离不会再变小。

## 提前终止

图搜索库通常不知道“目标”是谁（可能有多个目标，或满足某个条件即可）。BGL 的惯用法是：
用户访问者在 `examine_vertex(goal)` 时 **抛出异常**，算法外层捕获。本库提供 `found_goal`，
`astar_search` 内部捕获它并返回 `true`。这一机制对 BFS/Dijkstra 同样适用。

## 测试

[test_astar.cpp](../tests/test_astar.cpp)：随机障碍网格上与 Dijkstra 对拍全部距离；
提前终止且曼哈顿启发式检查的顶点数少于 `h=0`；不一致启发式下的重新打开。
