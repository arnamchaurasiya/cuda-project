#include "JohnsonMultiCore.h"

const int INF = numeric_limits<int>::max();
bool bellmanFordMultiCore(Graph &g, vector<int> &h)
{
    int V = g.getVertices();
    vector<Edge> edges = g.getEdges();
    h.assign(V, INF);
    h.push_back(0);

    for (int i = 0; i < V; i++)
    {
        edges.push_back({V, i, 0});
    }

    //Relaxing each edge (n-1) times for n edges
    for (int i = 0; i < V; i++)
    {
        #pragma omp parallel for shared(h)
        for (int j = 0; j < edges.size(); j++)
        {
            const auto &e = edges[j];
            if (e.u < h.size() && e.v < h.size())
            {
                if (h[e.u] != INF && h[e.u] + e.w < h[e.v])
                {
                    #pragma omp atomic write
                    h[e.v] = h[e.u] + e.w;
                }
            }
        }
    }
    //Checking for existence of negative cycle
    bool containsNegativeCycle = false;
    #pragma omp parallel for shared(h, edges) reduction(|| : containsNegativeCycle)
    for(int j=0; j<edges.size(); j++)
    {
        const auto &e = edges[j];
        if (e.u < h.size() && e.v < h.size())
        {
            if (h[e.u] != INF && h[e.u] + e.w < h[e.v])
            {
                containsNegativeCycle = true;
            }
        }
    }

    edges.resize(edges.size() - V);
    h.pop_back();
    return !containsNegativeCycle;
}

void dijkstraMultiCore(Graph &g, int src, const vector<vector<pair<int, int>>> &adj, vector<int> &dist)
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

void johnsonsMultiCore(Graph g)
{
    int V = g.getVertices();
    vector<Edge> edges = g.getEdges();
    vector<int> h;
    if (!bellmanFordMultiCore(g, h))
    {
        cout << "Check7" << endl;
        cout << "Negative weight cycle detected." << endl;
        return;
    }

    //parallel reweighting 
    vector<vector<pair<int, int>>> newAdj(V);
    #pragma omp parallel for shared(h, edges, newAdj)
    for (int j = 0; j < edges.size(); j++)
    {
        const auto &e = edges[j];
        if (e.u < h.size() && e.v < h.size())
        {
            int new_w = e.w + h[e.u] - h[e.v];
            #pragma omp critical
            {
                newAdj[e.u].emplace_back(e.v, new_w);
            }
        }
            
    }

    // parallelizing Dijkstra algo on all nodes
    vector<vector<int>> allDistances(V);
    #pragma omp parallel for shared(allDistances, newAdj, h)
    for (int u = 0; u < V; u++)
        {
            vector<int> dist;
            dijkstraMultiCore(g, u, newAdj, dist);
            for (int v = 0; v < V; v++)
            {
                if (dist[v] != INF)
                {
                    dist[v] = dist[v] - (h[u] - h[v]);
                }
            }
            allDistances[u] = dist;
    }

    //Displaying the output
    // cout << "Node: \t ";
    // for (int i = 0; i < V; i++)
    // {
    //     cout << i << "\t";
    // }
    // cout << endl;

    // for (int u = 0; u < V; u++)
    // {
    //     {
    //         cout << u << " : \t";
    //         for (int v = 0; v < V; v++)
    //         {
    //             if (allDistances[u][v] == INF)
    //             {
    //                 cout << "INF\t";
    //             }
    //             else
    //             {
    //                 cout << allDistances[u][v] << "\t";
    //             }
    //         }
    //         cout << endl;
    //     }
    // }
};