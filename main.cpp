#include "Graph.h"
#include "JohnsonSequential.h"
#include "JohnsonMultiCore.h"
#include "JohnsonCuda.h"
#include<chrono>

using namespace std;
using namespace std::chrono;

int main()
{
    // Create graph manually
    // Graph g(4);
    // g.addEdge(0, 1, 5);
    // g.addEdge(1, 2, 3);
    // g.printGraph();

    // Or from CSV
    cout<<"Program started......."<<endl;
    Graph graph = readGraphFromCSV("./graphData/graph_edges_10L.csv");
    // graph.printGraph();

    cout<<"Graph Created"<<endl;
    auto startSeq= high_resolution_clock::now();
    johnsonsSequential(graph);
    auto endSeq = high_resolution_clock::now();

    cout << "Sequential Part Done." << endl;
    auto startMultiCore = high_resolution_clock::now();
    johnsonsMultiCore(graph);
    auto endMultiCore = high_resolution_clock::now();

    cout << "MultiCore Part done" << endl;
    auto startCuda = high_resolution_clock::now();
    johnsonsCUDA(graph);
    auto endCuda = high_resolution_clock::now();

    cout << "CUDA Part done" << endl;
    auto durationSeq = duration_cast<milliseconds>(endSeq - startSeq);
    auto durationMultiCore = duration_cast<milliseconds>(endMultiCore - startMultiCore);
    auto durationCuda = duration_cast<milliseconds>(endCuda - startCuda);

    cout << "Time Calculation done." << endl;
    cout<<"Sequential Time: \t"<<durationSeq.count()<<endl;
    cout<<"Multicore Time: \t"<<durationMultiCore.count()<<endl;
    cout<<"Cuda Time: \t"<<durationCuda.count()<<endl;

    cout << "Program Finished......" << endl;
    return 0;
}