# 12 - 最大流（Edmonds-Karp）

[max_flow.hpp](../include/mini_graph/max_flow.hpp)

## 网络表示（与 BGL 相同的约定）

最大流需要在 **残量网络** 上工作，残量网络包含“反向边”（用于撤销已经推过去的流）。
BGL 不另建残量图，而是要求用户的图里每条边 `e` 都有一条配对的反向边，并提供三个边属性映射：

| 映射 | 含义 |
|---|---|
| `capacity[e]` | 容量（反向边为 0） |
| `residual[e]` | 残量，算法输出；流量 = capacity − residual |
| `rev[e]` | 配对的反向边 |

`add_flow_edge(u, v, cap, g, capacity, rev)` 一次添加一对边并登记映射。
映射使用以边 id 为下标的 `vector_property_map`，它会自动增长，所以可以边加边建。

## 算法

```
residual = capacity
loop:
  在残量网络上 BFS（只走 residual>0 的边），记录每个顶点的前驱边
  若 t 未被发现：结束
  沿前驱边回溯求瓶颈 delta
  沿路径：residual[e] -= delta; residual[rev[e]] += delta
  flow += delta
```

### 复用前面所有组件

- **残量网络** 就是 `filtered_graph<G, residual_positive>`（11）——谓词每次读取最新的 residual，
  所以增广后无需重建，视图自动“更新”；
- **增广路** 由 `breadth_first_search`（03）找出，前驱边由 `on_event<on_tree_edge>` 记录；
- 残量、容量、反向边都是 **属性映射**（02）。

整个算法的主体只有二十行左右。

### 为什么用 BFS（Edmonds-Karp）

Ford-Fulkerson 若任意选择增广路，在无理数容量下可能不终止，在整数下复杂度依赖最大流值。
BFS 保证每次走 **边数最少** 的增广路，可证明增广次数 O(VE)，总复杂度 O(VE²)，与容量大小无关。

### 反向边的作用

测试 `NeedsReverseEdgeCancellation`：若第一条路径是 0→1→2→3，此时 0→2→3 被 2→3 堵住，
只有经过反向边 2→1（残量 1）走 0→2→1→3 才能得到最大流 2。

## 最小割

最大流最小割定理：算法结束后，从 s 在残量网络中可达的顶点集合 S 与其补集构成最小割，
割容量等于最大流。`min_cut_source_side` 再做一次过滤图上的 BFS 得到 S。

## 测试

[test_max_flow.cpp](../tests/test_max_flow.cpp)：CLRS 示例（23），验证容量约束、流量守恒与最小割；
不连通；需要反向边撤销流量的例子；二分图最大匹配与匈牙利算法的随机对拍。
