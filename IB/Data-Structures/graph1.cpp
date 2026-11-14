#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>

using namespace std;

struct Edge {
    int to;
    int weight;
};

int main() {
    int n, m;
    cin >> n >> m;

    vector<vector<Edge>> graph(n);
    vector<int> in_degree(n, 0);

    for (int i = 0; i < m; ++i) {
        int u, v, w;
        cin >> u >> v >> w;
        graph[u].push_back({v, w});
        in_degree[v]++;
    }

    vector<int> ve(n, 0);
    vector<int> vl(n, 1e9);

    vector<int> topo_order;
    queue<int> q;

    for (int i = 0; i < n; ++i) {
        if (in_degree[i] == 0) q.push(i);
    }

    // ==========================================
    // Phase 1: Earliest start time (forward pass, take max)
    // ==========================================
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        topo_order.push_back(u);

        for (auto edge : graph[u]) {
            int v = edge.to;
            int w = edge.weight;

            // ve[v] = max(ve[v], ve[u] + w)
            if (ve[u] + w > ve[v]) {
                ve[v] = ve[u] + w;
            }

            in_degree[v]--;
            if (in_degree[v] == 0) q.push(v);
        }
    }

    // Total project time = earliest start time of the last node
    int project_time = ve[topo_order.back()];
    for (int i = 0; i < n; ++i) {
        vl[i] = project_time;
    }

    // ==========================================
    // Phase 2: Latest start time (backward pass, take min)
    // ==========================================
    for (int i = n - 1; i >= 0; --i) {
        int u = topo_order[i];

        for (auto edge : graph[u]) {
            int v = edge.to;
            int w = edge.weight;

            // vl[u] = min(vl[u], vl[v] - w)
            if (vl[v] - w < vl[u]) {
                vl[u] = vl[v] - w;
            }
        }
    }

    // ==========================================
    // Phase 3: Output results, mark critical path
    // ==========================================
    cout << "Node\tEarliest(ve)\tLatest(vl)\tSlack" << endl;
    for (int i = 0; i < n; ++i) {
        int slack = vl[i] - ve[i];
        cout << " " << i << "\t   " << ve[i] << "\t\t   " << vl[i] << "\t\t   " << slack;
        if (slack == 0) {
            cout << "  <-- Critical node!";
        }
        cout << endl;
    }

    return 0;
}
