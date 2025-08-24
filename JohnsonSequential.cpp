#include "JohnsonSequential.h"

const int INF = numeric_limits<int>::max();
bool bellmanFordSequential(Graph& g, vector<int> &h)
{
    int V = g.getVertices();
    vector<Edge> edges = g.getEdges();
    h.assign(V, INF);
    h.push_back(0);
    for (int i = 0; i < V; i++)
    {
        edges.push_back({V, i, 0});
    }
    for (int i = 0; i < V; i++)
    {
        for (const auto &e : edges)
        {
            if (h[e.u] != INF && h[e.u] + e.w < h[e.v])
                h[e.v] = h[e.u] + e.w;
        }
    }

    for (const auto &e : edges)
    {
        if (h[e.u] != INF && h[e.u] + e.w < h[e.v])
            return false;
    }

    edges.resize(edges.size() - V);
    h.pop_back();
    return true;
}

void dijkstraSequential(Graph& g, int src, const vector<vector<pair<int, int>>> &adj, vector<int> &dist)
{
    int V = g.getVertices();
    dist.assign(V, INF);
    dist[src] = 0;
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;
    pq.emplace(0, src);
    while (!pq.empty())
    {
        auto [d, u] = pq.top();
        pq.pop();
        if (d > dist[u])
            continue;
        for (auto [v, w] : adj[u])
        {
            if (dist[u] + w < dist[v])
            {
                dist[v] = dist[u] + w;
                pq.emplace(dist[v], v);
            }
        }
    }
}

void johnsonsSequential(Graph g)
{
    int V= g.getVertices();
    vector<Edge> edges = g.getEdges();
    vector<int> h;
    if (!bellmanFordSequential(g, h))
    {
        cout << "Negative weight cycle detected." << endl;
        return;
    }
    vector<vector<pair<int, int>>> newAdj(V);
    for (const auto &e : edges)
    {
        int new_w = e.w + h[e.u] - h[e.v]; // 22222222222222
        newAdj[e.u].emplace_back(e.v, new_w);
    }

    // cout << "Node: \t ";
    // for (int i = 0; i < V; i++)
    // {
    //     cout << i << "\t";
    // }
    // cout << endl;

    for (int u = 0; u < V; u++)
    {
        vector<int> dist;
        dijkstraSequential(g, u, newAdj, dist);
        // cout << u << " : \t";
        // for (int v = 0; v < V; v++)
        // {
        //     if (dist[v] == INF)
        //         cout << "INF\t";
        //     else
        //         cout << dist[v] - h[u] + h[v] << "\t";
        // }
        // cout << endl;
    }
};