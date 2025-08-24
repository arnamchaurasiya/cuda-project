#include "JohnsonCuda.h"

const int INF = numeric_limits<int>::max();

//=============== DEVICE FUNCTIONS ==================
__global__ void relaxEdgesKernel(Edge *D_edges, int *D_h, int E, bool *D_changed)
{
    // int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int idx = threadIdx.x;
    if (idx < E)
    {
        int u = D_edges[idx].u;
        int v = D_edges[idx].v;
        int w = D_edges[idx].w;
        if (D_h[u] != INF && D_h[u] + w < D_h[v])
        {
            atomicMin(&D_h[v], D_h[u] + w);
            *D_changed = true;
        }
    }
}

__global__ void reweightEdgesKernal(Edge *D_edges, int *D_h, int E)
{
    // int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int idx = threadIdx.x;
    if (idx < E)
    {
        int u = D_edges[idx].u;
        int v = D_edges[idx].v;
        int w = D_edges[idx].w;
        int new_w = w + D_h[u] - D_h[v];
        D_edges[idx].w = new_w;
    }
}

__global__ void dijkstraKernel(int *D_adj, int *D_weights, int *D_offset, int *D_dist, int *D_visited, int V, int startSrc)
{
    int idx = threadIdx.x;
    int src = startSrc + idx;
    if (src >= V)
        return;

    int *visited = D_visited + idx * V;

    for (int i = 0; i < V; i++)
    {
        visited[i] = 0;
        D_dist[idx * V + i] = INF;
    }
    D_dist[idx * V + src] = 0;

    for (int count = 0; count < V; count++)
    {
        int u = -1;
        int minDist = INF;

        // finding the min distance node which is not visited
        for (int v = 0; v < V; v++)
        {
            if (!visited[v] && D_dist[idx * V + v] < minDist)
            {
                minDist = D_dist[idx * V + v];
                u = v;
            }
        }
        if (u == -1)
            break;
        visited[u] = 1;

        // relaxing the edges
        for (int e = D_offset[u]; e < D_offset[u + 1]; e++)
        {
            int v = D_adj[e];
            int weight = D_weights[e];

            if (D_dist[idx * V + u] + weight < D_dist[idx * V + v])
                D_dist[idx * V + v] = D_dist[idx * V + u] + weight;
        }
    }
}

__global__ void unReweightEdgesKernal(int *D_distance, int *D_h, int V, int batchStart, int currentBatchSize)
{
    // int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int idx = threadIdx.x;
    if (idx >= currentBatchSize)
        return;
    int u = batchStart + idx;
    for (int i = 0; i < V; i++)
    {
        D_distance[idx * V + i] = D_distance[idx * V + i] - (D_h[u] - D_h[i]);
    }
}

// ==================== HOST FUNCTIONS =======================
bool bellmanFordCUDA(Graph &g, vector<int> &h)
{
    int V = g.getVertices();
    vector<Edge> edges = g.getEdges();
    h.assign(V, INF);
    h.push_back(0);
    int batch_size = 50000;

    for (int i = 0; i < V; i++)
    {
        edges.push_back({V, i, 0});
    }

    int totalEdges = edges.size();
    int *d_h;
    bool *d_changed;
    bool h_changed;

    cudaMalloc((void **)&d_h, (V + 1) * sizeof(int));
    cudaMalloc((void **)&d_changed, sizeof(bool));

    cudaMemcpy(d_h, h.data(), (V + 1) * sizeof(int), cudaMemcpyHostToDevice);

    Edge *d_batchEdges;
    cudaMalloc((void **)&d_batchEdges, batch_size * sizeof(Edge));

    for (int i = 0; i < V; i++)
    {
        h_changed = false;
        cudaMemcpy(d_changed, &h_changed, sizeof(bool), cudaMemcpyHostToDevice);
        for (int offset = 0; offset < totalEdges; offset += batch_size)
        {
            int currentBatchSize = std::min(batch_size, totalEdges - offset);
            cudaMemcpy(d_batchEdges, &edges[offset], currentBatchSize * sizeof(Edge), cudaMemcpyHostToDevice);

            // dim3 thread(256, 1, 1);
            // dim3 block( (currentBatchSize + 256-1)/256, 1, 1);
            dim3 thread(currentBatchSize, 1, 1);
            dim3 block(1, 1, 1);
            relaxEdgesKernel<<<block, thread>>>(d_batchEdges, d_h, currentBatchSize, d_changed);
            cudaDeviceSynchronize();
        }
        cudaMemcpy(&h_changed, d_changed, sizeof(bool), cudaMemcpyDeviceToHost);
        if (!h_changed)
            break;
    }

    h_changed = false;
    cudaMemcpy(d_changed, &h_changed, sizeof(bool), cudaMemcpyHostToDevice);
    for (int offset = 0; offset < totalEdges; offset += batch_size)
    {
        int currentBatchSize = std::min(batch_size, totalEdges - offset);
        cudaMemcpy(d_batchEdges, &edges[offset], currentBatchSize * sizeof(Edge), cudaMemcpyHostToDevice);
        // dim3 thread(256, 1, 1);
        // dim3 block((currentBatchSize + 256 -1)/256, 1, 1);
        dim3 thread(currentBatchSize, 1, 1);
        dim3 block(1, 1, 1);
        relaxEdgesKernel<<<block, thread>>>(d_batchEdges, d_h, currentBatchSize, d_changed);
        cudaDeviceSynchronize();
    }
    cudaMemcpy(&h_changed, d_changed, sizeof(bool), cudaMemcpyDeviceToHost);

    cudaFree(d_batchEdges);
    cudaFree(d_changed);

    if (h_changed == true)
    {
        cudaFree(d_h);
        return false; // since the graph contains negative weight cycles
    }

    cudaMemcpy(h.data(), d_h, V * sizeof(int), cudaMemcpyDeviceToHost);
    cudaFree(d_h);

    return true; // graph contains no negative weight cycle
}

void parallelReweighting(vector<Edge> &edges, vector<vector<pair<int, int>>> &newAdj, vector<int> &h, int V)
{
    int *d_h;
    int totalEdges = edges.size();
    int batch_size = 50000;

    cudaMalloc((void **)&d_h, V * sizeof(int));
    cudaMemcpy(d_h, h.data(), V * sizeof(int), cudaMemcpyHostToDevice);

    Edge *d_batchEdges;
    for (int offset = 0; offset < totalEdges; offset += batch_size)
    {
        int currentBatchSize = std::min(batch_size, totalEdges - offset);
        cudaMalloc((void **)&d_batchEdges, currentBatchSize * sizeof(Edge));
        cudaMemcpy(d_batchEdges, edges.data() + offset, currentBatchSize * sizeof(Edge), cudaMemcpyHostToDevice);
        // dim3 thread(256, 1, 1);
        // dim3 block((currentBatchSize + 256-1)/256, 1, 1);
        dim3 thread(currentBatchSize, 1, 1);
        dim3 block(1, 1, 1);
        reweightEdgesKernal<<<block, thread>>>(d_batchEdges, d_h, totalEdges);
        cudaDeviceSynchronize();
        cudaMemcpy(edges.data() + offset, d_batchEdges, currentBatchSize * sizeof(Edge), cudaMemcpyDeviceToHost);

        cudaFree(d_batchEdges);
    }

    for (int j = 0; j < edges.size(); j++)
    {
        const auto &e = edges[j];
        newAdj[e.u].emplace_back(e.v, e.w);
    }

    cudaFree(d_h);
}

void parallelDijkstra(vector<vector<pair<int, int>>> &adj, vector<vector<int>> &allDist, int V)
{
    // flattening the adjacency list
    vector<int> flatAdj;
    vector<int> flatWeights;
    vector<int> offset(V + 1, 0);
    for (int u = 0; u < V; u++)
    {
        offset[u + 1] = offset[u] + adj[u].size();
        for (auto &[v, w] : adj[u])
        {
            flatAdj.push_back(v);
            flatWeights.push_back(w);
        }
    }

    int batch_size = 50000;

    // transferring the flattened lists to device memory
    int *d_adj, *d_weights, *d_offset;
    cudaMalloc((void **)&d_adj, flatAdj.size() * sizeof(int));
    cudaMalloc((void **)&d_weights, flatWeights.size() * sizeof(int));
    cudaMalloc((void **)&d_offset, offset.size() * sizeof(int));

    cudaMemcpy(d_adj, flatAdj.data(), flatAdj.size() * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(d_weights, flatWeights.data(), flatWeights.size() * sizeof(int), cudaMemcpyHostToDevice);
    cudaMemcpy(d_offset, offset.data(), offset.size() * sizeof(int), cudaMemcpyHostToDevice);

    allDist.assign(V, vector<int>(V));

    int *d_dist, *d_visited;
    cudaMalloc((void **)&d_dist, batch_size * V * sizeof(int));
    cudaMalloc((void **)&d_visited, batch_size * V * sizeof(int));

    for (int batchStart = 0; batchStart < V; batchStart += batch_size)
    {
        int currentBatchSize = min(batch_size, V - batchStart);
        dim3 thread(currentBatchSize, 1, 1);
        dim3 block(1, 1, 1);

        dijkstraKernel<<<block, thread>>>(d_adj, d_weights, d_offset, d_dist, d_visited, V, batchStart);

        cudaDeviceSynchronize();
        for (int i = 0; i < currentBatchSize; i++)
        {
            cudaMemcpy(allDist[batchStart + i].data(), d_dist + i * V, V * sizeof(int), cudaMemcpyDeviceToHost);
        }
    }

    cudaFree(d_adj);
    cudaFree(d_weights);
    cudaFree(d_offset);
    cudaFree(d_dist);
    cudaFree(d_visited);
}

void parallelUnreweighting(vector<vector<int>> &allDist, int V, vector<int> &h)
{
    int batch_size = 50000;
    int *d_distance;
    int *d_h;
    cudaMalloc((void **)&d_h, h.size() * sizeof(int));
    cudaMemcpy(d_h, h.data(), h.size() * sizeof(int), cudaMemcpyHostToDevice);

    for (int batchStart = 0; batchStart < V; batchStart += batch_size)
    {
        int currentBatchSize = min(batch_size, V - batchStart);
        cudaMalloc((void **)&d_distance, currentBatchSize * V * sizeof(int));

        vector<int> flattenedBatch(currentBatchSize * V);
        for (int i = 0; i < currentBatchSize; i++)
        {
            memcpy(&flattenedBatch[i * V], allDist[batchStart + i].data(), V * sizeof(int));
        }
        cudaMemcpy(d_distance, flattenedBatch.data(), currentBatchSize * V * sizeof(int), cudaMemcpyHostToDevice);

        // dim3 thread(256, 1, 1);
        // dim3 block( (currentBatchSize + 256-1)/256, 1, 1);
        dim3 thread(currentBatchSize, 1, 1);
        dim3 block(1, 1, 1);
        unReweightEdgesKernal<<<block, thread>>>(d_distance, d_h, V, batchStart, currentBatchSize);
        cudaDeviceSynchronize();
        cudaMemcpy(flattenedBatch.data(), d_distance, currentBatchSize * V * sizeof(int), cudaMemcpyDeviceToHost);

        for (int i = 0; i < currentBatchSize; i++)
        {
            memcpy(allDist[batchStart + i].data(), &flattenedBatch[i * V], V * sizeof(int));
        }
        cudaFree(d_distance);
    }
    cudaFree(d_h);
}

void johnsonsCUDA(Graph g)
{
    // bellmanFord checking for negative weight cycle
    int V = g.getVertices();
    vector<Edge> edges = g.getEdges();
    vector<int> h;
    if (!bellmanFordCUDA(g, h))
    {
        cout << "Negative weight cycle detected." << endl;
        return;
    }

    // parallel reweighting
    vector<vector<pair<int, int>>> newAdj(V);
    parallelReweighting(edges, newAdj, h, V);

    // parallel dijkstra
    vector<vector<int>> allDistances;
    parallelDijkstra(newAdj, allDistances, V);

    // parallel unreweighting
    parallelUnreweighting(allDistances, V, h);
}