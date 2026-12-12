# 08 - 连通分量与强连通分量（Tarjan）

[connected_components.hpp](../include/mini_graph/connected_components.hpp)

## 无向图：connected_components

DFS 森林中每棵树恰好是一个连通分量。访问者只需两个事件：

```
start_vertex   -> ++count          新树的根 = 新分量
discover_vertex-> comp[u] = count-1
```

返回分量数，`comp[v]` 为 `0..k-1` 的编号。

## 有向图：strong_components（Tarjan）

一次 DFS，维护：

- `disc[v]`：发现时间；
- `low[v]`：从 v 的子树出发，经过若干树边加至多一条非树边，能到达的、**仍在栈上** 的顶点的最小 low；
- 一个顶点栈：顶点在发现时入栈，所属 SCC 确定时出栈。

当 `finish_vertex(u)` 时若 `low[u] == disc[u]`，u 是某个 SCC 中最早被发现的顶点（根），
栈中 u 及其以上的顶点构成该 SCC。

### 递归版本的“返回值”如何变成事件？

教科书写法：

```
for v in adj[u]:
  if v 未访问: dfs(v); low[u] = min(low[u], low[v])   // 子调用返回后
  elif v 在栈上: low[u] = min(low[u], disc[v])
```

“子调用返回后”在访问者模型中正好对应 **finish_edge(树边)**：04 中的 DFS 在子树结束、
弹出子帧后对那条树边调用 `finish_edge`。所以 Tarjan 被拆成：

| 事件 | 动作 |
|---|---|
| discover_vertex | 赋 disc/low，入栈 |
| back_edge / forward_or_cross_edge / finish_edge | 若目标在栈上：`low[u] = min(low[u], low[v])` |
| finish_vertex | `low==disc` 时弹出一个 SCC |

（使用 `low[v]` 而非 `disc[v]` 更新同样正确，只是 low 值不再是教科书定义，但 SCC 判定不变。）

横叉边的目标已完成（黑色），但若它仍在栈上，说明它属于一个尚未闭合的 SCC，必须参与更新；
若已出栈，它属于另一个已确定的 SCC，必须忽略 —— 这就是 `on_stack` 的作用。

### 编号的性质

SCC 按完成顺序编号，即 **缩点 DAG 的逆拓扑序**：汇点分量编号最小。

## 测试

[test_components.cpp](../tests/test_components.cpp)：无向分量与孤立点、CLRS 22.5 示例、DAG 全为单点分量、
与 Floyd 传递闭包“互相可达”判定的随机对拍。
