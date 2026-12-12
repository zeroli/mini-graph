# 14 - 图的输入输出与综合示例

[graph_io.hpp](../include/mini_graph/graph_io.hpp)，示例 [city_routes.cpp](../examples/city_routes.cpp)

## Graphviz 输出

`write_graphviz(os, g[, vertex_writer[, edge_writer]])` 输出 DOT 文本：
有向图用 `digraph` 与 `->`，无向图用 `graph` 与 `--`（通过 `directed_category` 在编译期选择）。

**写出器**是可调用对象 `f(ostream&, key)`，负责追加 `[...]` 属性。`make_label_writer(pm)`
把任意属性映射变成 label——I/O 代码只依赖属性映射概念，不关心属性存在捆绑结构体、外部
vector 还是计算出来的。这正是 BGL 中“算法 / 存储 / 输出”三者解耦的体现。

```cpp
write_graphviz(std::cout, g, make_label_writer(get(&City::name, g)),
               make_label_writer(get(&Road::km, g)));
// dot -Tpng out.dot -o out.png
```

## 边列表格式

```
n m
u v [w]
...
```

- `write_edge_list(os, g[, weight])`：写出；
- `read_edge_list<W>(is, with_weight)`：读入为 `edge_list_data`（n、边对、权重），
  **不**直接构造图，调用者可自由选择 adjacency_list、CSR（直接用边对构造）或矩阵。
- 头部损坏、行数不足、缺失权重、顶点越界都会抛 `std::runtime_error`。

## 综合示例

`city_routes` 用捆绑属性建一张城市路网，依次运行 Dijkstra（打印路径）、Kruskal（生成树总长），
最后输出 Graphviz。构建后运行 `build\examples\city_routes.exe`。

## 回顾

至此 mini-graph 覆盖了 BGL 的主干：

1. 概念层：graph_traits、属性映射、访问者；
2. 存储层：adjacency_list、adjacency_matrix、CSR，以及零拷贝适配器；
3. 算法层：BFS/DFS 骨架之上的 Dijkstra、Prim、A*、拓扑排序、强连通分量、最大流等；
4. 工具层：堆、并查集、I/O。

算法只通过概念访问图，因此同一份 Dijkstra 可以跑在任何存储或适配器上——这是泛型图引擎的核心设计。

## 测试

[test_graph_io.cpp](../tests/test_graph_io.cpp)：有向/无向 DOT 输出精确比对、带权边列表往返、各类格式错误。
