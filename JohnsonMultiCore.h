#include "Graph.h"
#include<iostream>
#include<vector>
#include<queue>
#include<omp.h>

bool bellmanFordMultiCore(Graph &g, vector<int> &h);
void dijkstraMultiCore(Graph &g, int src, const vector<vector<pair<int, int>>> &adj, vector<int> &dist);
void johnsonsMultiCore(Graph g);