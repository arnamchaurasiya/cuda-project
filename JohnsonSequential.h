#pragma once
#include "Graph.h"
#include<iostream>
#include<vector>
#include<queue>

using namespace std;

bool bellmanFordSequential(Graph& g, vector<int> &h);
void dijkstraSequential(Graph& g, int src, const vector<vector<pair<int, int>>> &adj, vector<int> &dist);
void johnsonsSequential(Graph g);