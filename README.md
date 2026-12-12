# mini-graph

一个模仿 Boost Graph Library 的教学用 C++17 纯头文件图算法库。

- 设计与提交计划见 [docs/00-plan.md](docs/00-plan.md)
- 每个提交对应 `docs/` 下的一篇文档，按编号顺序阅读即可跟随引擎的搭建过程。

## 构建

```powershell
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

## 文档索引

| # | 主题 |
|---|---|
| 00 | [计划](docs/00-plan.md) |
| 01 | [graph_traits 与 adjacency_list](docs/01-graph-traits-adjacency-list.md) |
| 02 | [属性映射](docs/02-property-map.md) |
| 03 | [访问者与 BFS](docs/03-visitors-bfs.md) |
| 04 | [DFS 与拓扑排序](docs/04-dfs-topological-sort.md) |
| 05 | [d 叉堆与 Dijkstra](docs/05-heap-dijkstra.md) |
| 06 | [Bellman-Ford 与 DAG 最短路](docs/06-bellman-ford-dag.md) |
| 07 | [最小生成树](docs/07-mst.md) |
| 08 | [连通分量](docs/08-components.md) |
| 09 | [邻接矩阵](docs/09-adjacency-matrix.md) |
| 10 | [CSR 图](docs/10-csr-graph.md) |
| 11 | [图适配器](docs/11-graph-adaptors.md) |
| 12 | [最大流](docs/12-max-flow.md) |
| 13 | [A* 搜索](docs/13-astar.md) |
| 14 | [图 I/O 与综合示例](docs/14-graph-io.md) |

示例：`build\examples\city_routes.exe`
