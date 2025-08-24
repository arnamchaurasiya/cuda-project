#include<iostream>
#include<vector>
#include<queue>
#include<chrono>
using namespace std;
using namespace std::chrono;

const int INF = numeric_limits<int>::max();
struct Edge
{
    int u, v, w;
};

class Graph
{
    public:
    int V;
    vector<Edge> edges;
    vector<vector<pair<int, int>>> adj;

    Graph(int V): V(V), adj(V){}
    void addEdge(int u, int v, int w)
    {
        edges.push_back({u, v, w});
        adj[u].emplace_back(v, w);
    }
    bool bellmanFord(vector<int> &h)
    {
        h.assign(V, INF);
        h.push_back(0);
        for(int i=0; i<V; i++)
        {
            edges.push_back({V, i, 0});
        }
        for(int i=0; i<V; i++)
        {
            for(const auto& e:edges)
            {
                if(h[e.u]!= INF && h[e.u]+ e.w < h[e.v])
                    h[e.v] = h[e.u] + e.w;
            }
        }

        for(const auto& e:edges)
        {
            if(h[e.u] != INF && h[e.u]+e.w < h[e.v])
                return false;            
        }

        edges.resize(edges.size() - V);
        h.pop_back();
        return true;
    }

    void dijkstra(int src, const vector<vector<pair<int, int>>>& adj, vector<int>& dist)
    {
        dist.assign(V, INF);
        dist[src] = 0;
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;
        pq.emplace(0, src);
        while(!pq.empty())
        {
            auto [d,u] = pq.top();
            pq.pop();
            if( d> dist[u]) continue;
            for(auto [v,w]: adj[u])
            {
                if( dist[u] + w < dist[v])
                {
                    dist[v] = dist[u]+w;
                    pq.emplace(dist[v], v);
                }
            }
        }
    }
    void johnsonsAlgorithm()
    {
        vector<int> h;
        if(!bellmanFord(h))
        {
            cout<<"Negative weight cycle detected."<<endl;
            return;
        }
        vector<vector<pair<int, int>>> newAdj(V);
        for(const auto& e: edges)
        {
            int new_w = e.w + h[e.u] - h[e.v];      //22222222222222
            newAdj[e.u].emplace_back(e.v, new_w);
        }

        for(int u=0; u<V; u++)
        {
            vector<int> dist;
            dijkstra(u, newAdj, dist);
            cout<<u<<" : \t";
            for(int v=0; v<V; v++)
            {
                if(dist[v] == INF)
                    cout<<"INF\t";
                else    
                    cout<<dist[v]- h[u]+h[v] <<"\t";
            }
            cout<<endl;
        }
    }
};
int main()
{
    int V;
    int E;
    cout<<"Enter the number of vertices and edges in the graph : ";
    cin >> V >> E;
    Graph g(V);
    cout<<"Enter the edges (u, v, w): "<<endl;
    for(int i=0; i<V; i++)
    {
        int u, v, w;
        cin>>u>>v>>w;
        g.addEdge(u, v, w);
    }

    auto start = high_resolution_clock::now();
    cout<<"All-pairs shortest paths:"<<endl;
    g.johnsonsAlgorithm();
    auto end = high_resolution_clock::now();
    auto duration = duration_cast<nanoseconds>(end-start);

    size_t edgeMem = E *sizeof(int) * 3;
    size_t graphMem = sizeof(Graph);        //2222222222222222222222222
    size_t adjListMem = V * sizeof(vector<pair<int, int>>);
    size_t totalMem = edgeMem + graphMem + adjListMem;

    cout<<"Estimated Time : "<<duration.count() << " nanoseconds"<<endl;
    cout<<"Estimated Memory : "<<totalMem<<" bytes ("<< (totalMem/1024.0)<<" KB)"<<endl;
    return 0;
}