#include "RecommendService.h"

int RecommendService::borrowCount(const std::string& isbn) const {
    int c = 0;
    for (int i = 0; i < lib.history.size(); ++i) {
        if (lib.history[i].type == TRANS_BORROW && isbn == lib.history[i].isbn) ++c;
    }
    return c;
}

void RecommendService::sortByScore(DynamicArray<Suggestion>& list, int limit) {
    list.sort([](const Suggestion& a, const Suggestion& b) { return a.score > b.score; });
    while (list.size() > limit) list.removeAt(list.size() - 1);
}

DynamicArray<Suggestion> RecommendService::sameCategory(const std::string& isbn, int limit) {
    DynamicArray<Suggestion> out;
    int* u = lib.vertexOf.find(isbn);
    if (!u) return out;
    DynamicArray<int> cand = lib.bookGraph.bfs(*u, 2, EDGE_SAME_CATEGORY);
    for (int i = 0; i < cand.size(); ++i) {
        const std::string& id = lib.bookGraph.label(cand[i]);
        Book* b = lib.books.find(id);
        if (!b || b->available <= 0) continue;
        Suggestion s = {id, borrowCount(id)};
        out.pushBack(s);
    }
    sortByScore(out, limit);
    return out;
}

DynamicArray<Suggestion> RecommendService::byHistoryOfBook(const std::string& isbn, int limit) {
    DynamicArray<Suggestion> out;
    int* u = lib.vertexOf.find(isbn);
    if (!u) return out;
    const DynamicArray<Edge>& es = lib.bookGraph.neighbors(*u);
    for (int i = 0; i < es.size(); ++i) {
        if (es[i].type != EDGE_SAME_READER || lib.bookGraph.isRemoved(es[i].to)) continue;
        Suggestion s = {lib.bookGraph.label(es[i].to), es[i].weight};
        out.pushBack(s);
    }
    sortByScore(out, limit);
    return out;
}

DynamicArray<Suggestion> RecommendService::byHistoryOfReader(const std::string& cmnd, int limit) {
    DynamicArray<Suggestion> out;
    int n = lib.bookGraph.vertexCount();
    if (n == 0) return out;
    bool* own = new bool[n]();
    int* score = new int[n]();
    for (int i = 0; i < lib.history.size(); ++i) {
        const Transaction& tr = lib.history[i];
        int* v = tr.type == TRANS_BORROW && cmnd == tr.cmnd ? lib.vertexOf.find(tr.isbn) : nullptr;
        if (v) own[*v] = true;
    }
    for (int u = 0; u < n; ++u) {
        if (!own[u]) continue;
        const DynamicArray<Edge>& es = lib.bookGraph.neighbors(u);
        for (int i = 0; i < es.size(); ++i) {
            if (es[i].type == EDGE_SAME_READER) score[es[i].to] += es[i].weight;
        }
    }
    for (int v = 0; v < n; ++v) {
        if (own[v] || score[v] == 0 || lib.bookGraph.isRemoved(v)) continue;
        Suggestion s = {lib.bookGraph.label(v), score[v]};
        out.pushBack(s);
    }
    delete[] own;
    delete[] score;
    sortByScore(out, limit);
    return out;
}

int RecommendService::groups(int type, DynamicArray<int>& group) {
    return lib.bookGraph.components(type, group);
}
