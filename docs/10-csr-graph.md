# 10 - 压缩稀疏行图（CSR）

[compressed_sparse_row_graph.hpp](../include/mini_graph/compressed_sparse_row_graph.hpp)

## 为什么现代图引擎都用 CSR

`adjacency_list` 的每个顶点有一个独立的 `std::vector`，遍历邻居时要先解引用到堆上的另一块内存；
大图上这意味着大量 cache miss。CSR 把整张图压成 **3 个连续数组**：

```
rowstart : [0, 2, 2, 4, 5, 5]        大小 V+1
column   : [1, 2, 0, 1, 3]           大小 E，第 i 条边的目标点
eprops   : [...]                     大小 E，第 i 条边的属性
```

u 的出边是 `column[rowstart[u] .. rowstart[u+1])`。遍历是纯顺序访问，可被硬件预取，
也便于 SIMD、分块并行、内存映射到磁盘。代价是 **只读**：插入一条边要移动后面所有元素。

| | adjacency_list | CSR |
|---|---|---|
| 每条边开销 | stored_edge + 全局边表记录 | 1 个 size_t |
| 遍历局部性 | 每个顶点一次跳转 | 完全连续 |
| 修改 | 支持 | 不支持（构造后只读） |
| 出度 | O(1) | O(1)：`rowstart[u+1]-rowstart[u]` |

## 构造：计数排序

输入是未排序的边序列（`edges_are_unsorted` 标签，与 Boost 同名）：

1. 统计每个源点的出度：`rowstart[u+1]++`；
2. 前缀和：`rowstart[i+1] += rowstart[i]`，得到每段的起点；
3. 复制一份起点作为写指针 `pos`，逐条边写入 `column[pos[u]++]`，边属性随之写入同一槽位。

整体 O(V+E)，且是 **稳定** 的：同一源点的边保持输入顺序。

## 描述符

- 边 id = 在 `column` 中的下标，所以 `edge_index_bound = E`，外部边属性映射照常工作；
- `out_edge_iterator` 只保存 `{column 指针, 源点, 下标}`；
- `edge_iterator` 按 id 递增遍历，当 id 越过 `rowstart[src+1]` 时推进源点（自动跳过空行）。

CSR 只存出边（`in_edge_iterator = void`），因此它是 IncidenceGraph 而非 BidirectionalGraph。
需要入边时，可以对转置后的边再建一个 CSR（Boost 的 `bidirectionalS` CSR 就是这样做的）。

## 测试

[test_csr.cpp](../tests/test_csr.cpp)：rowstart/column 布局、稳定性、空行、`edges(g)` 顺序、
属性随边重排、在 CSR 上运行 Dijkstra 与 Tarjan。
