// 最小示例：确认头文件可被包含、工程可构建。
#include <mini_graph/config.hpp>

#include <iostream>

int main() {
  std::cout << "mini-graph " << MINI_GRAPH_VERSION_MAJOR << "." << MINI_GRAPH_VERSION_MINOR
            << "\n";
  return 0;
}
