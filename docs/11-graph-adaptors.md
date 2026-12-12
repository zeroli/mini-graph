# 11 - 图适配器：reverse_graph 与 filtered_graph

[graph_adaptors.hpp](../include/mini_graph/graph_adaptors.hpp)

## 思想

适配器是一个“视图”：持有底层图的引用，**不复制任何数据**，只重新实现概念接口。
因为算法只依赖概念，所以适配器可以直接交给任何算法，也可以层层嵌套。

## reverse_graph

把每条边反向：

| reverse_graph 上的操作 | 底层实现 |
|---|---|
| `out_edges(v, rg)` | `in_edges(v, g)`，再交换端点 |
| `in_edges(v, rg)` | `out_edges(v, g)`，再交换端点 |
| `edge(u, v, rg)` | `edge(v, u, g)` |
| `rg[e]` | `g[e]` |

- 要求底层为 BidirectionalGraph（编译期 `static_assert`）。
- 边描述符类型与底层相同，只是 `source/target` 互换，**id 不变**。由于所有存储都按 id 存放边属性，
  `rg[e]`、`get(&Cap::w, g)`、`make_edge_vector_map` 在反向图上原样有效。
- `reversed_edge_iterator` 是一个只做“交换端点”的变换迭代器。

典型用途：在反向图上 BFS 求“哪些点能到达 t”；Kosaraju SCC 的第二遍；从终点出发的 Dijkstra（用于 A* 启发式预处理）。

## filtered_graph

只保留满足谓词的边/顶点：**边被保留 ⇔ 边谓词为真且两个端点都被保留**。

- `filter_iterator<Pred, It>` 在构造与 `++` 时跳过不满足谓词的元素；
  顶点、边、出边、入边迭代器都是对底层迭代器的过滤。
- 组合谓词 `edge_ok` 持有指向适配器的指针，所以适配器 **禁止拷贝**，避免迭代器悬垂。
- `num_vertices/num_edges` 与 Boost 一致返回 **底层图** 的数量（O(1)）。这一点很关键：
  算法用 `num_vertices` 给按顶点下标寻址的外部属性分配空间，若返回过滤后的数量就会越界。
  真正的顶点集合以 `vertices(fg)` 为准；`out_degree` 需要实际数一遍，为 O(deg)。

典型用途：
- 网络流的 **残量网络** = 过滤掉残量为 0 的边（下一提交使用）；
- 删除割点/桥后观察连通性；
- 按权重阈值、时间窗口等只看子图。

## 组合

```cpp
auto rg = make_reverse_graph(g);
filtered_graph<decltype(rg), decltype(pred)> frg(rg, pred);   // 反向 + 过滤
```

## 测试

[test_adaptors.cpp](../tests/test_adaptors.cpp)：反向图的度、边查询、属性访问、反向可达性、反向图上 Dijkstra；
边过滤、顶点过滤后的连通分量（删去割点）、两种适配器嵌套。
