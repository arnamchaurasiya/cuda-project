#pragma once
#include<vector>
#include<iostream>
#include<chrono>
using namespace std;
struct Edge
{
    int u, v, w;
};

// struct TimeMemory
// {
//     chrono::nanoseconds duration;
//     size_t memory;
// };
class Graph
{
    int V;
    vector<Edge> edges;
    vector<vector<pair<int, int>>> adj;

    public:
        int getVertices();
        vector<Edge> getEdges();
        Graph(int V) : V(V), adj(V) {}
        void addEdge(int u, int v, int w);
        void printGraph();
};

Graph readGraphFromCSV(const string &fileName);