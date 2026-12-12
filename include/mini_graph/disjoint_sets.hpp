#pragma once
// 并查集（Disjoint Sets / Union-Find）。
//
// 两个经典优化：
//   - 按秩合并（union by rank）：矮树挂到高树下，树高 O(log n)
//   - 路径压缩（path compression）：find 时把路径上的节点直接指向根
// 合用后单次操作的均摊复杂度为 O(α(n))，α 为反阿克曼函数，实际中 ≤ 4。
//
// 与 BGL 一致，rank 与 parent 都是属性映射，因此元素可以是任意顶点类型。

#include <cstddef>
#include <vector>

#include "property_map.hpp"

namespace mini_graph {

template <class RankMap, class ParentMap>
class disjoint_sets {
 public:
  disjoint_sets(RankMap rank, ParentMap parent) : rank_(rank), parent_(parent) {}

  template <class E>
  void make_set(E x) {
    put(parent_, x, x);
    put(rank_, x, 0);
  }

  // 迭代式两遍路径压缩：先找根，再把路径上每个节点直接指向根。
  template <class E>
  E find_set(E x) {
    E root = x;
    while (get(parent_, root) != root) root = get(parent_, root);
    while (x != root) {
      E next = get(parent_, x);
      put(parent_, x, root);
      x = next;
    }
    return root;
  }

  template <class E>
  void link(E a, E b) {  // a、b 必须是根
    if (a == b) return;
    auto ra = get(rank_, a), rb = get(rank_, b);
    if (ra < rb) {
      put(parent_, a, b);
    } else {
      put(parent_, b, a);
      if (ra == rb) put(rank_, a, ra + 1);
    }
  }

  // 返回是否真的发生了合并（两者原本不在同一集合）。
  template <class E>
  bool union_set(E a, E b) {
    E ra = find_set(a), rb = find_set(b);
    if (ra == rb) return false;
    link(ra, rb);
    return true;
  }

 private:
  RankMap rank_;
  ParentMap parent_;
};

// 便捷类型：元素为 0..n-1，自带存储。
class disjoint_sets_with_storage {
  using Map = iterator_property_map<std::vector<std::size_t>::iterator, identity_property_map>;

 public:
  explicit disjoint_sets_with_storage(std::size_t n) : rank_(n, 0), parent_(n) {
    for (std::size_t i = 0; i < n; ++i) parent_[i] = i;
  }
  std::size_t find_set(std::size_t x) { return ds().find_set(x); }
  bool union_set(std::size_t a, std::size_t b) { return ds().union_set(a, b); }

  // 统计不同集合的数量。
  std::size_t count_sets() {
    std::size_t c = 0;
    for (std::size_t i = 0; i < parent_.size(); ++i)
      if (find_set(i) == i) ++c;
    return c;
  }

 private:
  disjoint_sets<Map, Map> ds() {
    return {Map(rank_.begin(), {}), Map(parent_.begin(), {})};
  }
  std::vector<std::size_t> rank_;
  std::vector<std::size_t> parent_;
};

}  // namespace mini_graph
