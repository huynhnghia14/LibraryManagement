#include "Graph.h"
#include "LinkedList.h"

int Graph::addVertex(const std::string& isbn) {
    adj.pushBack(DynamicArray<Edge>());
    labels.pushBack(isbn);
    removed.pushBack(0);
    return labels.size() - 1;
}

void Graph::addHalfEdge(int u, int v, int type, int w) {
    DynamicArray<Edge>& es = adj[u];
    for (int i = 0; i < es.size(); ++i) {
        if (es[i].to == v && es[i].type == type) {
            es[i].weight += w;
            return;
        }
    }
    Edge e = {v, type, w};
    es.pushBack(e);
}

void Graph::addEdge(int u, int v, int type, int w) {
    if (u == v || u < 0 || v < 0 || u >= vertexCount() || v >= vertexCount()) return;
    bool isNew = true;
    const DynamicArray<Edge>& es = adj[u];
    for (int i = 0; i < es.size(); ++i) {
        if (es[i].to == v && es[i].type == type) isNew = false;
    }
    addHalfEdge(u, v, type, w);
    addHalfEdge(v, u, type, w);
    if (isNew) ++edgeCount_;
}

void Graph::removeVertex(int u) {
    if (u >= 0 && u < vertexCount()) removed[u] = 1;
}

void Graph::clear() {
    adj.clear();
    labels.clear();
    removed.clear();
    edgeCount_ = 0;
}

DynamicArray<int> Graph::bfs(int s, int maxDepth, int type) const {
    DynamicArray<int> result;
    int n = vertexCount();
    if (s < 0 || s >= n || removed[s]) return result;
    bool* visited = new bool[n]();
    int* dist = new int[n]();
    LinkedList<int> queue;                           // hàng đợi cài bằng danh sách liên kết đơn
    queue.pushBack(s);
    visited[s] = true;
    int u;
    while (queue.popFront(u)) {
        if (dist[u] == maxDepth) continue;
        const DynamicArray<Edge>& es = adj[u];
        for (int i = 0; i < es.size(); ++i) {
            int v = es[i].to;
            if (es[i].type != type || visited[v] || removed[v]) continue;
            visited[v] = true;
            dist[v] = dist[u] + 1;
            queue.pushBack(v);
            result.pushBack(v);
        }
    }
    delete[] visited;
    delete[] dist;
    return result;
}

int Graph::components(int type, DynamicArray<int>& group) {
    int n = vertexCount();
    group.clear();
    for (int i = 0; i < n; ++i) group.pushBack(-1);
    int count = 0;
    for (int s = 0; s < n; ++s) {
        if (removed[s] || group[s] != -1) continue;
        dfs(s, [&](int u) { group[u] = count; }, type);
        ++count;
    }
    return count;
}
