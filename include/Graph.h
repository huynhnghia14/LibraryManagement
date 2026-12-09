#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include "DynamicArray.h"

enum EdgeType { EDGE_SAME_CATEGORY = 0, EDGE_SAME_READER = 1 };

struct Edge {
    int to;
    int type;                                       // EdgeType
    int weight;                                     // cạnh loại 1: số độc giả cùng mượn 2 sách
};

// Đồ thị vô hướng biểu diễn bằng danh sách kề – đỉnh là sách, dùng để gợi ý (BFS / DFS)
class Graph {
    DynamicArray<DynamicArray<Edge> > adj;          // adj[u] = danh sách cạnh kề của u
    DynamicArray<std::string> labels;               // ISBN của đỉnh i
    DynamicArray<char> removed;                     // xóa lười: đỉnh bị xóa không được duyệt
    int edgeCount_;

    void addHalfEdge(int u, int v, int type, int w);

    template <typename F>
    void dfsRec(int u, int type, bool* visited, F& visit) {
        visited[u] = true;
        visit(u);
        const DynamicArray<Edge>& es = adj[u];
        for (int i = 0; i < es.size(); ++i) {
            int v = es[i].to;
            if (es[i].type == type && !visited[v] && !removed[v]) dfsRec(v, type, visited, visit);
        }
    }

public:
    Graph() : edgeCount_(0) {}

    int  addVertex(const std::string& isbn);
    void addEdge(int u, int v, int type, int w = 1);   // vô hướng; cạnh đã có thì cộng dồn trọng số
    void removeVertex(int u);
    void clear();

    // Các đỉnh cách s không quá maxDepth bước theo cạnh loại type (không gồm s), theo thứ tự BFS
    DynamicArray<int> bfs(int s, int maxDepth, int type) const;

    // Duyệt sâu từ s theo cạnh loại type, gọi visit(u) cho mỗi đỉnh
    template <typename F>
    void dfs(int s, F visit, int type) {
        if (s < 0 || s >= vertexCount() || removed[s]) return;
        bool* visited = new bool[vertexCount()]();
        dfsRec(s, type, visited, visit);
        delete[] visited;
    }

    // Đếm thành phần liên thông; group[u] = số thứ tự thành phần của đỉnh u (-1 nếu đã xóa)
    int components(int type, DynamicArray<int>& group);

    const DynamicArray<Edge>& neighbors(int u) const { return adj[u]; }
    const std::string& label(int u) const { return labels[u]; }
    bool isRemoved(int u) const { return removed[u] != 0; }
    int  vertexCount() const { return labels.size(); }
    int  edgeCount() const { return edgeCount_; }
};

#endif
