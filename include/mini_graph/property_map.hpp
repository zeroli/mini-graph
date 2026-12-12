#pragma once
// 属性映射（Property Map）：把“键 -> 值”的访问抽象成统一的 get/put 接口。
//
// BGL 算法从不直接访问 distance[v] 这样的数组，而是写成：
//     put(dist, v, get(dist, u) + get(weight, e));
// 这样同一个算法可以使用：
//   - 外部 std::vector（iterator_property_map / vector_property_map）
//   - std::map（associative_property_map）
//   - 图内部的捆绑属性（bundle_property_map，例如 get(&Road::km, g)）
//   - 常量（constant_property_map，例如所有边权为 1）
//   - 计算得到的值（identity / edge_index）
//
// 约定：属性映射按值传递，必须是“轻量句柄”——拷贝后仍指向同一份数据。

#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#include "graph_traits.hpp"

namespace mini_graph {

// ---- 属性映射类别 ----
struct readable_property_map_tag {};
struct writable_property_map_tag {};
struct read_write_property_map_tag : readable_property_map_tag, writable_property_map_tag {};
struct lvalue_property_map_tag : read_write_property_map_tag {};

// property_traits：与 graph_traits 同理，属性映射的类型萃取。
template <class PM>
struct property_traits {
  using key_type = typename PM::key_type;
  using value_type = typename PM::value_type;
  using reference = typename PM::reference;
  using category = typename PM::category;
};

// ---- 1. 恒等映射：get(m, k) == k ----
template <class T>
struct typed_identity_property_map {
  using key_type = T;
  using value_type = T;
  using reference = T;
  using category = readable_property_map_tag;

  T operator[](const T& k) const { return k; }
  friend T get(const typed_identity_property_map&, const T& k) { return k; }
};
using identity_property_map = typed_identity_property_map<std::size_t>;

// ---- 2. 迭代器属性映射：value = it[index(k)] ----
// 最常用的外部属性：std::vector + 顶点索引映射。不拥有数据。
template <class RAIter, class IndexMap>
class iterator_property_map {
 public:
  using key_type = typename property_traits<IndexMap>::key_type;
  using value_type = typename std::iterator_traits<RAIter>::value_type;
  using reference = typename std::iterator_traits<RAIter>::reference;
  using category = lvalue_property_map_tag;

  iterator_property_map() = default;
  iterator_property_map(RAIter it, IndexMap idx) : it_(it), idx_(idx) {}

  reference operator[](const key_type& k) const { return it_[get(idx_, k)]; }
  friend reference get(const iterator_property_map& m, const key_type& k) { return m[k]; }
  friend void put(const iterator_property_map& m, const key_type& k, const value_type& v) {
    m[k] = v;
  }

 private:
  RAIter it_{};
  IndexMap idx_{};
};

template <class RAIter, class IndexMap>
iterator_property_map<RAIter, IndexMap> make_iterator_property_map(RAIter it, IndexMap idx) {
  return {it, idx};
}

// ---- 3. vector_property_map：自己拥有存储（shared_ptr 共享），按需自动增长 ----
// 适合作为算法内部的默认映射（颜色、距离……）。
template <class T, class IndexMap = identity_property_map>
class vector_property_map {
 public:
  using key_type = typename property_traits<IndexMap>::key_type;
  using value_type = T;
  using reference = typename std::vector<T>::reference;
  using category = lvalue_property_map_tag;

  explicit vector_property_map(std::size_t n = 0, const T& init = T(), IndexMap idx = IndexMap())
      : data_(std::make_shared<std::vector<T>>(n, init)), init_(init), idx_(idx) {}

  reference operator[](const key_type& k) const {
    std::size_t i = get(idx_, k);
    if (i >= data_->size()) data_->resize(i + 1, init_);
    return (*data_)[i];
  }
  friend reference get(const vector_property_map& m, const key_type& k) { return m[k]; }
  friend void put(const vector_property_map& m, const key_type& k, const T& v) { m[k] = v; }

  std::vector<T>& storage() const { return *data_; }

 private:
  std::shared_ptr<std::vector<T>> data_;
  T init_;
  IndexMap idx_;
};

// ---- 4. 关联容器属性映射：包装 std::map / std::unordered_map（不拥有） ----
template <class Map>
class associative_property_map {
 public:
  using key_type = typename Map::key_type;
  using value_type = typename Map::mapped_type;
  using reference = value_type&;
  using category = lvalue_property_map_tag;

  associative_property_map() = default;
  explicit associative_property_map(Map& m) : m_(&m) {}

  reference operator[](const key_type& k) const { return (*m_)[k]; }
  friend reference get(const associative_property_map& m, const key_type& k) { return m[k]; }
  friend void put(const associative_property_map& m, const key_type& k, const value_type& v) {
    m[k] = v;
  }

 private:
  Map* m_ = nullptr;
};

template <class Map>
associative_property_map<Map> make_assoc_property_map(Map& m) {
  return associative_property_map<Map>(m);
}

// ---- 5. 常量属性映射：所有键都映射到同一个值（例如单位边权） ----
template <class K, class V>
struct constant_property_map {
  using key_type = K;
  using value_type = V;
  using reference = V;
  using category = readable_property_map_tag;

  V value{};
  V operator[](const K&) const { return value; }
  friend V get(const constant_property_map& m, const K&) { return m.value; }
};

template <class K, class V>
constant_property_map<K, V> make_constant_property_map(const V& v) {
  return {v};
}

// ---- 6. 丢弃写入的映射：可写但什么都不做（不需要某个输出时使用） ----
template <class K, class V>
struct dummy_property_map {
  using key_type = K;
  using value_type = V;
  using reference = V;
  using category = writable_property_map_tag;
  friend void put(const dummy_property_map&, const K&, const V&) {}
};

// =================== 与图相关的属性 ===================

// 属性标签：get(vertex_index, g) / get(edge_index, g)
struct vertex_index_t {};
struct edge_index_t {};
inline constexpr vertex_index_t vertex_index{};
inline constexpr edge_index_t edge_index{};

// vecS 风格的图，顶点描述符本身就是下标，因此顶点索引映射就是恒等映射。
template <class G>
typed_identity_property_map<typename graph_traits<G>::vertex_descriptor> get(vertex_index_t,
                                                                              const G&) {
  return {};
}

// 边索引映射：读取边描述符中的 id。
template <class Edge>
struct edge_id_map {
  using key_type = Edge;
  using value_type = std::size_t;
  using reference = std::size_t;
  using category = readable_property_map_tag;
  std::size_t operator[](const Edge& e) const { return e.m_id; }
  friend std::size_t get(const edge_id_map&, const Edge& e) { return e.m_id; }
};

template <class G>
edge_id_map<typename graph_traits<G>::edge_descriptor> get(edge_index_t, const G&) {
  return {};
}

// 便捷函数：为每个顶点创建一个外部属性（vector 存储）。
template <class T, class G>
vector_property_map<T, typed_identity_property_map<typename graph_traits<G>::vertex_descriptor>>
make_vertex_vector_map(const G& g, const T& init = T()) {
  return vector_property_map<T,
                             typed_identity_property_map<typename graph_traits<G>::vertex_descriptor>>(
      num_vertices(g), init);
}

// 便捷函数：为每条边创建一个外部属性，以边 id 为下标。
template <class T, class G>
vector_property_map<T, edge_id_map<typename graph_traits<G>::edge_descriptor>> make_edge_vector_map(
    const G& g, const T& init = T()) {
  return vector_property_map<T, edge_id_map<typename graph_traits<G>::edge_descriptor>>(
      edge_index_bound(g), init);
}

// ---- 7. 捆绑属性映射：get(&Bundle::member, g) ----
// G 可以是 const 限定的，此时得到只读映射。
template <class G, class Key, class Bundle, class T>
class bundle_property_map {
 public:
  using key_type = Key;
  using value_type = T;
  using reference = std::conditional_t<std::is_const<G>::value, const T&, T&>;
  using category = lvalue_property_map_tag;

  bundle_property_map() = default;
  bundle_property_map(G* g, T Bundle::*p) : g_(g), p_(p) {}

  reference operator[](const Key& k) const { return (*g_)[k].*p_; }
  friend reference get(const bundle_property_map& m, const Key& k) { return m[k]; }
  friend void put(const bundle_property_map& m, const Key& k, const T& v) { m[k] = v; }

 private:
  G* g_ = nullptr;
  T Bundle::*p_ = nullptr;
};

namespace detail {
// 根据 Bundle 是顶点属性还是边属性，选择键类型。
template <class G, class Bundle>
using bundle_key_t = std::conditional_t<
    std::is_same<Bundle, typename std::remove_const_t<G>::vertex_property_type>::value,
    typename graph_traits<std::remove_const_t<G>>::vertex_descriptor,
    typename graph_traits<std::remove_const_t<G>>::edge_descriptor>;
}  // namespace detail

template <class G, class Bundle, class T,
          class = typename std::remove_const_t<G>::vertex_property_type>
bundle_property_map<G, detail::bundle_key_t<G, Bundle>, Bundle, T> get(T Bundle::*p, G& g) {
  return {&g, p};
}

}  // namespace mini_graph
