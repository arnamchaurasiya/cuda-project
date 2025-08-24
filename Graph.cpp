#include "Graph.h"
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <algorithm> // Add this for std::remove and std::find_if
#include <cctype>    // Add this for isspace
using namespace std;

int Graph::getVertices()
{
    return V;
}

vector<Edge> Graph::getEdges()
{
    return edges;
}
void Graph::addEdge(int u, int v, int w)
{
    edges.push_back({u, v, w});
    adj[u].emplace_back(v, w);
}

void Graph::printGraph()
{
    for (int u = 0; u < V; ++u)
    {
        cout << u << " -> ";
        for (auto &[v, w] : adj[u])
        {
            cout << "(" << v << ", " << w << ") ";
        }
        cout << endl;
    }
}

Graph readGraphFromCSV(const string& fileName)
{
    ifstream file(fileName);
    if (!file.is_open())
    {
        cerr << "Error opening file!" << endl;
        exit(1);
    }
    string line;
    int max_node = 0;

    // Trim whitespace from each string
    auto trim = [](string &s)
    {
        s.erase(s.begin(), find_if(s.begin(), s.end(), [](int ch)
                                   { return !isspace(ch); }));
        s.erase(find_if(s.rbegin(), s.rend(), [](int ch)
                        { return !isspace(ch); })
                    .base(),
                s.end());
    };

    while(getline(file, line))
    {
        // Remove quotes if present
        line.erase(remove(line.begin(), line.end(), '\"'), line.end());

        stringstream ss(line);
        string u_str, v_str, w_str;
        getline(ss, u_str, ',');
        getline(ss, v_str, ',');
        getline(ss, w_str);
        

        trim(u_str);
        trim(v_str);
        trim(w_str);
        max_node = max(max_node, max(stoi(u_str), stoi(v_str)));
    }
    Graph g(max_node + 1); // +1 for 0-based indexing
    file.clear();
    file.seekg(0);
    while (getline(file, line) )
    {
        // Remove quotes if present
        line.erase(remove(line.begin(), line.end(), '\"'), line.end());

        stringstream ss(line);
        string u_str, v_str, w_str;
        getline(ss, u_str, ',');
        getline(ss, v_str, ',');
        getline(ss, w_str);

        trim(u_str);
        trim(v_str);
        trim(w_str);

        int u = stoi(u_str);
        int v = stoi(v_str);
        int w = stoi(w_str);
        g.addEdge(u, v, w);
    }
    return g;
}