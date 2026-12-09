#include "Graph.h"

#include <cassert>
#include <iostream>

// 0 - 1 - 2 - 3 (cạnh loại 0), 4 - 5 (loại 0), 0 = 4 (loại 1)
void build(Graph& g) {
    for (int i = 0; i < 6; ++i) g.addVertex("B" + std::to_string(i));
    g.addEdge(0, 1, EDGE_SAME_CATEGORY);
    g.addEdge(1, 2, EDGE_SAME_CATEGORY);
    g.addEdge(2, 3, EDGE_SAME_CATEGORY);
    g.addEdge(4, 5, EDGE_SAME_CATEGORY);
    g.addEdge(0, 4, EDGE_SAME_READER);
}

void testBfsRespectsDepthAndType() {
    Graph g;
    build(g);
    DynamicArray<int> d1 = g.bfs(0, 1, EDGE_SAME_CATEGORY);
    assert(d1.size() == 1 && d1[0] == 1);
    DynamicArray<int> d2 = g.bfs(0, 2, EDGE_SAME_CATEGORY);
    assert(d2.size() == 2 && d2[1] == 2);                 // thứ tự BFS: 1 rồi 2
    DynamicArray<int> all = g.bfs(0, 10, EDGE_SAME_CATEGORY);
    assert(all.size() == 3);                              // không đi qua cạnh loại 1 sang 4
    assert(g.bfs(0, 10, EDGE_SAME_READER).size() == 1);
}

void testDfsAndComponents() {
    Graph g;
    build(g);
    int visited = 0;
    g.dfs(1, [&](int) { ++visited; }, EDGE_SAME_CATEGORY);
    assert(visited == 4);
    DynamicArray<int> group;
    assert(g.components(EDGE_SAME_CATEGORY, group) == 2);
    assert(group[0] == group[3] && group[0] != group[4]);
}

void testEdgeWeightAccumulates() {
    Graph g;
    build(g);
    g.addEdge(4, 0, EDGE_SAME_READER, 2);
    assert(g.edgeCount() == 5);                           // không tạo cạnh mới
    const DynamicArray<Edge>& es = g.neighbors(0);
    for (int i = 0; i < es.size(); ++i) {
        if (es[i].to == 4) assert(es[i].weight == 3);
    }
    g.addEdge(2, 2, EDGE_SAME_CATEGORY);                  // khuyên bị bỏ qua
    assert(g.edgeCount() == 5);
}

void testRemovedVertexIsSkipped() {
    Graph g;
    build(g);
    g.removeVertex(2);
    assert(g.bfs(0, 10, EDGE_SAME_CATEGORY).size() == 1); // 3 chỉ nối qua 2
    DynamicArray<int> group;
    assert(g.components(EDGE_SAME_CATEGORY, group) == 3 && group[2] == -1);
}

int main() {
    testBfsRespectsDepthAndType();
    testDfsAndComponents();
    testEdgeWeightAccumulates();
    testRemovedVertexIsSkipped();
    std::cout << "test_graph: passed" << std::endl;
    return 0;
}
