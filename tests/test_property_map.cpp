#include "mini_test.h"

#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/property_map.hpp>

#include <map>
#include <string>
#include <vector>

using namespace mini_graph;

// 一个只依赖 get/put 的泛型函数：对任意属性映射都适用。
template <class PM, class K>
void increment(PM pm, const K& k) {
  put(pm, k, get(pm, k) + 1);
}

TEST(PropertyMap, IteratorPropertyMap) {
  std::vector<int> data{10, 20, 30};
  auto pm = make_iterator_property_map(data.begin(), identity_property_map());
  EXPECT_EQ(get(pm, 1), 20);
  put(pm, 2, 99);
  EXPECT_EQ(data[2], 99);
  increment(pm, 0);
  EXPECT_EQ(data[0], 11);
  pm[1] = 5;
  EXPECT_EQ(data[1], 5);
}

TEST(PropertyMap, VectorPropertyMapSharesStorageAndGrows) {
  vector_property_map<int> a(2, 7);
  auto b = a;  // 拷贝后共享同一份数据
  put(b, 1, 3);
  EXPECT_EQ(get(a, 1), 3);
  EXPECT_EQ(get(a, 10), 7);  // 越界自动增长并使用初值
  EXPECT_EQ(a.storage().size(), 11u);
}

TEST(PropertyMap, AssociativePropertyMap) {
  std::map<std::string, int> m;
  auto pm = make_assoc_property_map(m);
  put(pm, std::string("x"), 1);
  increment(pm, std::string("x"));
  EXPECT_EQ(m["x"], 2);
}

TEST(PropertyMap, ConstantAndDummy) {
  auto c = make_constant_property_map<int>(4.5);
  EXPECT_EQ(get(c, 123), 4.5);
  dummy_property_map<int, int> d;
  put(d, 1, 2);  // 无副作用，只需能编译
  static_assert(std::is_same<property_traits<decltype(c)>::category,
                             readable_property_map_tag>::value, "");
}

struct VP {
  std::string name;
};
struct EP {
  double w = 0;
};

TEST(PropertyMap, BundleAndIndexMaps) {
  using G = adjacency_list<directedS, VP, EP>;
  G g(2);
  g[0].name = "a";
  auto e = add_edge(0, 1, EP{2.5}, g).first;

  auto names = get(&VP::name, g);
  auto weights = get(&EP::w, g);
  EXPECT_EQ(get(names, 0), std::string("a"));
  put(names, 1, std::string("b"));
  EXPECT_EQ(g[1].name, std::string("b"));
  EXPECT_EQ(get(weights, e), 2.5);
  increment(weights, e);
  EXPECT_EQ(g[e].w, 3.5);

  const G& cg = g;
  auto cw = get(&EP::w, cg);
  static_assert(std::is_same<decltype(get(cw, e)), const double&>::value, "");

  auto vidx = get(vertex_index, g);
  EXPECT_EQ(get(vidx, 1), 1u);
  auto eidx = get(edge_index, g);
  EXPECT_EQ(get(eidx, e), 0u);
}

TEST(PropertyMap, ExternalVertexAndEdgeMaps) {
  adjacency_list<undirectedS> g(3);
  auto e1 = add_edge(0, 1, g).first;
  auto e2 = add_edge(1, 2, g).first;
  auto color = make_vertex_vector_map<int>(g, -1);
  auto flow = make_edge_vector_map<double>(g, 0.0);
  put(color, 2, 1);
  put(flow, e2, 1.5);
  EXPECT_EQ(get(color, 0), -1);
  EXPECT_EQ(get(color, 2), 1);
  EXPECT_EQ(get(flow, e1), 0.0);
  EXPECT_EQ(get(flow, edge(2, 1, g).first), 1.5);  // 从另一端取到同一条边
}
