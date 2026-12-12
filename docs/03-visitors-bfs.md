# 03 - 访问者与广度优先搜索（BFS）

## 访问者模式

遍历算法只负责“走”，所有“做什么”都通过访问者回调注入。BFS 的事件点：

```
initialize_vertex(u)   搜索开始前，对每个顶点
discover_vertex(u)     u 第一次被发现（白 -> 灰）
examine_vertex(u)      u 出队
examine_edge(e)        检查 u 的每条出边
tree_edge(e)           目标是白色 —— 成为 BFS 树边
non_tree_edge(e)       目标非白
  gray_target(e)       目标是灰色（仍在队列中）
  black_target(e)      目标是黑色（已完成）
finish_vertex(u)       u 的出边全部检查完毕（灰 -> 黑）
```

### 两种定制方式

1. **继承 + 名字隐藏**：继承 `default_bfs_visitor`，定义同名模板成员函数即可“覆盖”。
   访问者以模板参数传入，调用在编译期决议，没有虚函数开销。
2. **事件访问者组合**：每个小访问者声明 `event_filter`（只关心一个事件），
   `make_bfs_visitor(a, b, c)` 把它们存入 `std::tuple`；
   `invoke_visitors<Tag>` 用 `std::apply` + 折叠表达式 + `if constexpr` 只调用匹配者。

内置事件访问者见 [visitors.hpp](../include/mini_graph/visitors.hpp)：
`record_predecessors`、`record_distances`、`stamp_times`，以及包装任意 lambda 的 `on_event<Tag>(f)`。

## 三色标记

白（未发现）/ 灰（已发现、在队列中）/ 黑（处理完）。颜色本身也是一个属性映射，
因此调用者可以复用、检查或预先设置颜色（例如把某些顶点涂黑以“屏蔽”它们）。

## breadth_first_visit：通用遍历骨架

```
把源点涂灰、discover、入队
while 队列非空:
  u = top(); pop(); examine_vertex(u)
  for e in out_edges(u):
    examine_edge(e)
    if color[v]==白: tree_edge; 涂灰; discover; push(v)
    else: non_tree_edge; gray_target / black_target
  涂黑; finish_vertex(u)
```

缓冲区 `Buffer` 是模板参数，只需要 `push/top/pop/empty`。
**把 FIFO 换成按距离排序的可修改堆，这个骨架就变成了 Dijkstra 与 Prim**（见 05、07）。

- `breadth_first_visit`：不初始化颜色，支持多源（迭代器区间）。
- `breadth_first_search`：先把所有顶点初始化为白色再访问；颜色映射可省略。

## 测试

[test_bfs.cpp](../tests/test_bfs.cpp)：无权最短距离与前驱、发现顺序与灰色目标事件、继承式访问者、多源访问。
