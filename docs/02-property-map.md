# 02 - 属性映射（Property Map）

## 动机

图算法需要大量“附着在顶点/边上”的数据：权重、距离、前驱、颜色、流量……
如果算法直接写 `dist[v]`，就把数据的 **存放方式** 写死了。BGL 的做法是再抽象一层：

```cpp
put(dist, v, get(dist, u) + get(weight, e));
```

`dist`、`weight` 是任意满足“属性映射概念”的对象，它们可能是：

| 映射 | 说明 | 文件中的类型 |
|------|------|-------------|
| 外部数组 | `vector` + 索引映射 | `iterator_property_map` |
| 自有数组 | 共享所有权、按需增长 | `vector_property_map` |
| 关联容器 | `std::map` 等 | `associative_property_map` |
| 常量 | 例如单位权重 | `constant_property_map` |
| 计算值 | 恒等、边 id | `typed_identity_property_map`、`edge_id_map` |
| 图内部捆绑属性 | `get(&Road::km, g)` | `bundle_property_map` |
| 丢弃写入 | 不关心某个输出 | `dummy_property_map` |

这与 `graph_traits` 是同一种思想：**算法只依赖概念，不依赖具体存储**。

## property_traits 与类别

`property_traits<PM>` 萃取 `key_type / value_type / reference / category`。
类别标签形成继承层次：

```
readable ─┐
          ├─ read_write ── lvalue
writable ─┘
```

`lvalue` 表示 `get` 返回真正的引用（可以 `pm[k] = v`），恒等映射这类“计算出来的值”则只是 readable。

## 关键约定：属性映射是轻量句柄，按值传递

BGL 算法签名几乎都是 `template <class DistMap> void f(..., DistMap d)`（按值）。
因此属性映射必须“拷贝后仍指向同一份数据”：

- `iterator_property_map` 只保存迭代器（不拥有数据）；
- `vector_property_map` 用 `shared_ptr<vector>` 共享存储——这是它作为算法内部默认映射的原因；
- `bundle_property_map` 只保存图指针和成员指针。

## 索引映射：外部属性与图的桥梁

外部数组需要把描述符变成下标：

- 顶点：本库只支持 vecS，描述符就是下标，所以 `get(vertex_index, g)` 返回恒等映射；
- 边：边描述符中的 `m_id` 就是全局边表下标，`get(edge_index, g)` 返回 `edge_id_map`，
  `edge_index_bound(g)` 给出数组大小。

于是：

```cpp
auto color = make_vertex_vector_map<int>(g, -1);    // 顶点 -> int
auto flow  = make_edge_vector_map<double>(g, 0.0);  // 边   -> double
```

## 捆绑属性映射

`get(&Bundle::member, g)` 通过 **成员指针** 生成映射；
根据 `Bundle` 是否等于图的 `vertex_property_type`，在编译期决定键是顶点还是边。
如果传入的是 `const G&`，`reference` 自动变为 `const T&`，从类型层面保证只读。

（限制：若顶点属性与边属性是同一类型，会被当作顶点映射。）

## get/put 为什么写成 hidden friend？

每个映射的 `get/put` 都定义为类内 `friend`，只能通过 ADL 找到。
这避免了全局重载集合膨胀，也避免不同映射之间的重载歧义。

## 测试

[test_property_map.cpp](../tests/test_property_map.cpp) 用一个只依赖 `get/put` 的泛型
`increment` 函数作用于各种映射，验证接口统一；并测试共享存储、自动增长、const 只读、索引映射。
