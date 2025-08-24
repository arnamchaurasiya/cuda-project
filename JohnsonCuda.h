#pragma once
#include "Graph.h"
#include<iostream>
#include<vector>
#include<queue>

using namespace std;

//Host functions
bool bellmanFordCUDA(Graph &g, vector<int> &h);
void parallelReweighting(vector<Edge> &edges, vector<vector<pair<int, int>>> &newAdj, vector<int> &h, int V);
void parallelDijkstra(vector<vector<pair<int, int>>> &adj, vector<vector<int>> &allDist, int V);
void parallelUnreweighting(vector<vector<int>> &allDist, int V, vector<int> &h);
void johnsonsCUDA(Graph g);