#pragma once
// mini-graph 的全局配置与版本号。
// 所有公共符号都位于命名空间 mini_graph 中（对应 Boost.Graph 的 boost 命名空间）。

#define MINI_GRAPH_VERSION_MAJOR 0
#define MINI_GRAPH_VERSION_MINOR 1

namespace mini_graph {

// 占位类型：表示“没有属性”。对应 boost::no_property。
struct no_property {};

}  // namespace mini_graph
