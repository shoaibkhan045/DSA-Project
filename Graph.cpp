#include "Graph.h"
#include <utility>

using namespace std;

Graph::Graph() {
    numNodes = 0;
    numEdges = 0;
    loadKarateClub();
}

void Graph::loadKarateClub() {
    numNodes = 34;
    adjList.assign(numNodes, vector<int>());
    adjMatrix.assign(numNodes, vector<double>(numNodes, 0.0));

    // Standard 78 undirected edges of Zachary's Karate Club (0-indexed: 0..33)
    const vector<pair<int, int>> edges = {
        {0, 1}, {0, 2}, {0, 3}, {0, 4}, {0, 5}, {0, 6}, {0, 7}, {0, 8},
        {0, 10}, {0, 11}, {0, 12}, {0, 13}, {0, 17}, {0, 19}, {0, 21}, {0, 31},
        {1, 2}, {1, 3}, {1, 7}, {1, 13}, {1, 17}, {1, 19}, {1, 21}, {1, 30},
        {2, 3}, {2, 7}, {2, 8}, {2, 9}, {2, 13}, {2, 27}, {2, 28}, {2, 32},
        {3, 7}, {3, 12}, {3, 13},
        {4, 6}, {4, 10},
        {5, 6}, {5, 10}, {5, 16},
        {6, 16},
        {8, 30}, {8, 32}, {8, 33},
        {9, 33},
        {13, 33},
        {14, 32}, {14, 33},
        {15, 32}, {15, 33},
        {18, 32}, {18, 33},
        {19, 33},
        {20, 32}, {20, 33},
        {22, 32}, {22, 33},
        {23, 25}, {23, 27}, {23, 29}, {23, 32}, {23, 33},
        {24, 25}, {24, 27}, {24, 31},
        {25, 31}, {25, 32},
        {26, 29}, {26, 33},
        {27, 33},
        {28, 31}, {28, 33},
        {29, 32}, {29, 33},
        {30, 32}, {30, 33},
        {31, 33},
        {32, 33}
    };

    numEdges = static_cast<int>(edges.size());

    for (size_t i = 0; i < edges.size(); i++) {
        int u = edges[i].first;
        int v = edges[i].second;

        adjList[u].push_back(v);
        adjList[v].push_back(u);

        adjMatrix[u][v] = 1.0;
        adjMatrix[v][u] = 1.0;
    }

    // One-hot identity features (size 34 per node)
    features.assign(numNodes, vector<double>(numNodes, 0.0));
    for (int i = 0; i < numNodes; i++) {
        features[i][i] = 1.0;
    }

    // Ground-truth faction labels (0 = Mr. Hi side, 1 = Officer / John A. side)
    labels = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
        0, 0, 0, 0, 1, 1, 0, 0, 1, 0,
        1, 0, 1, 1, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1
    };
}

vector<PeerPartition> Graph::partitionGraph(int numPeers) const {
    vector<PeerPartition> partitions;
    if (numPeers <= 0 || numNodes == 0) {
        return partitions;
    }

    partitions.resize(numPeers);

    // Assign nodes round-robin so 34 nodes split evenly (~12, 11, 11 for 3 peers)
    for (int node = 0; node < numNodes; node++) {
        int p = node % numPeers;
        partitions[p].globalNodeIds.push_back(node);
        partitions[p].features.push_back(features[node]);
        partitions[p].labels.push_back(labels[node]);
    }

    // Build local induced adjacency matrix for each peer's own nodes
    for (int p = 0; p < numPeers; p++) {
        int localN = static_cast<int>(partitions[p].globalNodeIds.size());
        partitions[p].adj.assign(localN, vector<double>(localN, 0.0));

        for (int i = 0; i < localN; i++) {
            for (int j = 0; j < localN; j++) {
                int gu = partitions[p].globalNodeIds[i];
                int gv = partitions[p].globalNodeIds[j];
                partitions[p].adj[i][j] = adjMatrix[gu][gv];
            }
        }
    }

    return partitions;
}