#ifndef GRAPH_H
#define GRAPH_H

#include <vector>

struct PeerPartition {
    std::vector<int> globalNodeIds;
    std::vector<std::vector<double>> features;
    std::vector<std::vector<double>> adj;
    std::vector<int> labels;
};

class Graph {
public:
    int numNodes;
    int numEdges;
    std::vector<std::vector<int>> adjList;
    std::vector<std::vector<double>> adjMatrix;
    std::vector<std::vector<double>> features;
    std::vector<int> labels;

    Graph();
    void loadKarateClub();
    std::vector<PeerPartition> partitionGraph(int numPeers) const;
};

#endif