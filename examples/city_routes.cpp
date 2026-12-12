// 示例：城市路网。综合使用 adjacency_list、捆绑属性、Dijkstra、Kruskal 与 Graphviz 输出。
#include <mini_graph/adjacency_list.hpp>
#include <mini_graph/dijkstra_shortest_paths.hpp>
#include <mini_graph/graph_io.hpp>
#include <mini_graph/minimum_spanning_tree.hpp>

#include <iostream>
#include <string>
#include <vector>

using namespace mini_graph;

struct City {
  std::string name;
};
struct Road {
  int km = 0;
};

int main() {
  using G = adjacency_list<undirectedS, City, Road>;
  G g;
  const char* names[] = {"北京", "天津", "济南", "南京", "上海", "郑州", "武汉"};
  for (auto n : names) add_vertex(City{n}, g);
  auto road = [&](int u, int v, int km) { add_edge(u, v, Road{km}, g); };
  road(0, 1, 120);
  road(1, 2, 330);
  road(0, 5, 690);
  road(2, 3, 620);
  road(3, 4, 300);
  road(2, 5, 450);
  road(5, 6, 530);
  road(6, 3, 540);

  auto dist = make_vertex_vector_map<int>(g);
  auto pred = make_vertex_vector_map<std::size_t>(g);
  dijkstra_shortest_paths(g, 0, pred, dist, get(&Road::km, g));
  std::cout << "从北京出发的最短路：\n";
  for (std::size_t v = 0; v < num_vertices(g); ++v) {
    std::vector<std::size_t> path;
    for (auto u = v;; u = get(pred, u)) {
      path.push_back(u);
      if (get(pred, u) == u) break;
    }
    std::cout << "  " << g[v].name << " " << get(dist, v) << "km: ";
    for (auto it = path.rbegin(); it != path.rend(); ++it)
      std::cout << g[*it].name << (it + 1 == path.rend() ? "\n" : " -> ");
  }

  std::vector<typename graph_traits<G>::edge_descriptor> mst;
  kruskal_minimum_spanning_tree(g, std::back_inserter(mst), get(&Road::km, g));
  int total = 0;
  for (auto e : mst) total += g[e].km;
  std::cout << "最小生成树总长 " << total << "km\n\nGraphviz:\n";
  write_graphviz(std::cout, g, make_label_writer(get(&City::name, g)),
                 make_label_writer(get(&Road::km, g)));
}
