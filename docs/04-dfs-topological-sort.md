# 04 - 深度优先搜索、拓扑排序与环检测

## DFS 事件

```
initialize_vertex(u)    初始化
start_vertex(u)         每棵 DFS 树的根
discover_vertex(u)      白 -> 灰
examine_edge(e)
tree_edge(e)            目标为白
back_edge(e)            目标为灰（当前路径上的祖先）
forward_or_cross_edge(e) 目标为黑
finish_edge(e)          边处理完毕（树边在子树结束后触发）
finish_vertex(u)        灰 -> 黑
```

## 边分类 —— DFS 最重要的产物

| 目标颜色 | 分类 | 含义 |
|---|---|---|
| 白 | 树边 | 进入新顶点 |
| 灰 | 回边 | 指向递归栈上的祖先，**有向图存在环 ⇔ 存在回边** |
| 黑 | 前向/横叉边 | 指向已完成的顶点 |

### 无向图的父边问题

无向图里，树边 `u-v` 从 v 的出边表里还会再看到一次（指向灰色的 u）。
这不是环，需要跳过。实现在栈帧中保存“到达该顶点的那条树边”，按 **边 id** 比较；
因此两条平行边 `0-1` 仍能正确识别为环（另一条边的 id 不同）。

## 显式栈实现

递归 DFS 在 20 万个顶点的链上就会栈溢出。[depth_first_search.hpp](../include/mini_graph/depth_first_search.hpp)
用 `vector<Frame>` 模拟递归，每帧保存 `{顶点, 父树边, 当前出边迭代器, 结束迭代器}`。
迭代器保存在帧中，所以“返回”后能从上次的位置继续——这正是递归调用栈隐式保存的状态。

注意：`push_back` 可能使对 `stack.back()` 的引用失效，压栈后不能再使用旧引用。

## 应用

### 括号定理与时间戳
`stamp_times(d, t, on_discover_vertex{})` 与 `stamp_times(f, t, on_finish_vertex{})` 记录时间；
后代的 `[d,f]` 区间严格嵌套在祖先区间内。

### 拓扑排序
DAG 中按 **完成时间逆序** 排列即为拓扑序：若 `u->v`，v 一定先于 u 完成。
`topological_sort` 只是一个在 `finish_vertex` 输出顶点、在 `back_edge` 抛出 `not_a_dag` 的访问者。
与 Boost 一致，输出为完成顺序（即逆拓扑序），调用者自行反转。

### 环检测
`has_cycle(g)`：是否出现回边。

**这里能看到 BGL 的威力：拓扑排序与环检测各自只有十几行，全部逻辑都是访问者。**

## 测试

[test_dfs.cpp](../tests/test_dfs.cpp)：五种边分类、括号定理、DFS 森林起点、无向图父边/平行边、拓扑序、
环抛异常、20 万深度链不溢出。
