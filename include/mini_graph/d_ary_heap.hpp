#pragma once
// 可修改的 d 叉堆（d_ary_heap_indirect）：支持 decrease-key 的优先队列。
//
// “indirect”：堆中只存放键（顶点），优先级通过属性映射 DistMap 间接读取；
// 另有一个 IndexInHeapMap 记录每个顶点在堆数组中的位置，于是 update(v) 能在
// O(log n) 内找到 v 并上浮。std::priority_queue 不支持这一点，只能“懒删除”。
//
// 接口与 fifo_queue 一致（push/top/pop/empty），因此可以直接放进
// breadth_first_visit 骨架中 —— 这就是 Dijkstra。

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <utility>
#include <vector>

#include "property_map.hpp"

namespace mini_graph {

template <class Value, std::size_t Arity, class IndexInHeapMap, class DistMap,
          class Compare = std::less<typename property_traits<DistMap>::value_type>>
class d_ary_heap_indirect {
  static_assert(Arity >= 2, "Arity 至少为 2");

 public:
  using size_type = std::size_t;
  static constexpr size_type npos = std::numeric_limits<size_type>::max();

  d_ary_heap_indirect(DistMap dist, IndexInHeapMap index, Compare cmp = Compare())
      : dist_(dist), index_(index), cmp_(cmp) {}

  bool empty() const { return data_.empty(); }
  size_type size() const { return data_.size(); }
  const Value& top() const { return data_.front(); }

  void push(const Value& v) {
    put(index_, v, data_.size());
    data_.push_back(v);
    sift_up(data_.size() - 1);
  }

  void pop() {
    put(index_, data_.front(), npos);
    if (data_.size() == 1) {
      data_.pop_back();
      return;
    }
    data_.front() = data_.back();
    put(index_, data_.front(), size_type{0});
    data_.pop_back();
    sift_down(0);
  }

  bool contains(const Value& v) const { return get(index_, v) != npos; }

  // v 的优先级被减小（变得“更优”）后调用。
  void update(const Value& v) { sift_up(get(index_, v)); }

  void push_or_update(const Value& v) {
    if (contains(v)) update(v);
    else push(v);
  }

 private:
  static size_type parent(size_type i) { return (i - 1) / Arity; }
  static size_type child(size_type i, size_type k) { return i * Arity + k + 1; }

  bool better(const Value& a, const Value& b) const { return cmp_(get(dist_, a), get(dist_, b)); }

  void place(size_type i, const Value& v) {
    data_[i] = v;
    put(index_, v, i);
  }

  // 用“空洞上移”代替反复 swap：只在最终位置写一次被移动的元素。
  void sift_up(size_type i) {
    Value moving = data_[i];
    while (i > 0) {
      size_type p = parent(i);
      if (!better(moving, data_[p])) break;
      place(i, data_[p]);
      i = p;
    }
    place(i, moving);
  }

  void sift_down(size_type i) {
    Value moving = data_[i];
    const size_type n = data_.size();
    for (;;) {
      size_type first = child(i, 0);
      if (first >= n) break;
      size_type best = first;
      size_type last = std::min(first + Arity, n);
      for (size_type c = first + 1; c < last; ++c)
        if (better(data_[c], data_[best])) best = c;
      if (!better(data_[best], moving)) break;
      place(i, data_[best]);
      i = best;
    }
    place(i, moving);
  }

  std::vector<Value> data_;
  DistMap dist_;
  IndexInHeapMap index_;
  Compare cmp_;
};

}  // namespace mini_graph
