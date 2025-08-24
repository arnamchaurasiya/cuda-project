#include <iostream>
#include <vector>
#include <queue>
#include <limits>
#include <tuple>
#include <chrono>
#include <utility>

using namespace std;
using namespace std::chrono;


// Define a large value to represent infinity
const int INF = numeric_limits<int>::max();

// Structure to represent an edge in the graph
struct Edge {
    int u, v, w; // u: source vertex, v: destination vertex, w: weight of the edge
};

// Class to represent a graph and implement Johnson's algorithm
class Graph {
    int V; // Number of vertices
    vector<Edge> edges; // List of all edges in the graph
    vector<vector<pair<int, int>>> adj; // Adjacency list representation

public:
    // Constructor to initialize the graph with V vertices
    Graph(int V) : V(V), adj(V) {}

    // Function to add an edge to the graph
    void addEdge(int u, int v, int w) {
        edges.push_back({u, v, w}); // Add to edge list
        adj[u].emplace_back(v, w);  // Add to adjacency list
    }

    // Bellman-Ford algorithm to detect negative weight cycles and compute h values
    bool bellmanFord(vector<int>& h) {
        h.assign(V, INF); // Initialize distances to infinity
        h.push_back(0);   // Add extra node s with index V and distance 0

        // Add zero-weight edges from the extra node to all other nodes
        for (int i = 0; i < V; ++i)
            edges.push_back({V, i, 0});

        // Relax all edges V times
        for (int i = 0; i < V; ++i) {
            for (const auto& e : edges) {
                if (h[e.u] != INF && h[e.u] + e.w < h[e.v])
                    h[e.v] = h[e.u] + e.w;
            }
        }

        // Check for negative weight cycles
        for (const auto& e : edges) {
            if (h[e.u] != INF && h[e.u] + e.w < h[e.v])
                return false; // Negative cycle detected
        }

        // Remove the extra node and its edges
        edges.resize(edges.size() - V); // Remove extra edges
        h.pop_back();                   // Remove extra node
        return true; // No negative cycles found
    }

    // Dijkstra's algorithm to find shortest paths from a source vertex
    void dijkstra(int src, const vector<vector<pair<int, int>>>& adj, vector<int>& dist) {
        dist.assign(V, INF); // Initialize distances to infinity
        dist[src] = 0;       // Distance to source is 0

        // Min-heap priority queue to select the vertex with the smallest distance
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;
        pq.emplace(0, src);

        while (!pq.empty()) {
            auto [d, u] = pq.top(); pq.pop();
            if (d > dist[u]) continue; // Skip if we have already found a better path

            // Explore all adjacent vertices
            for (auto [v, w] : adj[u]) {
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    pq.emplace(dist[v], v);
                }
            }
        }
    }

    // Johnson's algorithm to compute all-pairs shortest paths
    void johnsonsAlgorithm() {
        vector<int> h; // Potential function h(v) for reweighting

        // Step 1: Run Bellman-Ford to compute h values
        if (!bellmanFord(h)) {
            cout << "Negative weight cycle detected.\n";
            return;
        }

        // Step 2: Reweight all edges to eliminate negative weights
        vector<vector<pair<int, int>>> newAdj(V);
        for (const auto& e : edges) {
            int new_w = e.w + h[e.u] - h[e.v]; // Reweight the edge
            newAdj[e.u].emplace_back(e.v, new_w);
        }

        // Step 3: Run Dijkstra's algorithm from each vertex
        for (int u = 0; u < V; ++u) {
            vector<int> dist;
            dijkstra(u, newAdj, dist);

            // Adjust distances to reflect original weights and print the result
            for (int v = 0; v < V; ++v) {
                if (dist[v] == INF)
                    cout << "INF ";
                else
                    cout << dist[v] - h[u] + h[v] << " ";
            }
            cout << "\n";
        }
    }
};

int main() {
    int V, E;
    cout << "Enter number of vertices and edges: ";
    cin >> V >> E;
    Graph g(V);
    cout << "Enter edges (u v w):\n";
    for (int i = 0; i < E; ++i) {
        int u, v, w;
        cin >> u >> v >> w;
        g.addEdge(u, v, w);
    }
    // Measure execution time
    auto start = high_resolution_clock::now();
    cout << "All-pairs shortest paths:\n";
    g.johnsonsAlgorithm();
    // End timing
    auto end = high_resolution_clock::now();
    duration<double> elapsed = end - start;
    cout << "\nExecution Time: " << elapsed.count() << " seconds\n";

    // Approximate memory estimation
    size_t edgeMem = E * sizeof(int) * 3; // each edge: u, v, w
    size_t graphMem = sizeof(Graph); // base graph object
    size_t adjListMem = V * sizeof(vector<pair<int, int>>); // adjacency list structure
    size_t totalMem = graphMem + edgeMem + adjListMem;

    cout << "Estimated Memory Used: ~" << totalMem << " bytes (" << totalMem / 1024.0 << " KB)\n";

    return 0;
}
