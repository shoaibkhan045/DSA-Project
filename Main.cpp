// Main.cpp
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include "GCNModel.h"
#include "DHTRing.h"
#include "MerkleTree.h"
#include "FedAvg.h"

using namespace std;

int main() {
    // Simple 4-node graph with 2 features per node
    vector<vector<double>> features = {
        {1.0, 0.5},
        {0.5, 1.0},
        {1.5, 0.2},
        {0.2, 1.5}
    };

    // Adjacency matrix (0/1 connections)
    vector<vector<int>> adj = {
        {0, 1, 1, 0},
        {1, 0, 0, 1},
        {1, 0, 0, 1},
        {0, 1, 1, 0}
    };

    // Target labels across 4 peers
    vector<vector<double>> peerTargets = {
        {1.2, 1.0, 1.4, 0.9},
        {1.1, 1.1, 1.3, 1.0},
        {1.3, 0.9, 1.5, 0.8},
        {1.0, 1.2, 1.2, 1.1}
    };

    vector<string> peerNames = {"Peer_1", "Peer_2", "Peer_3", "Peer_4"};
    int numFeatures = 2;

    vector<GCNModel> peerModels;
    for (size_t i = 0; i < peerNames.size(); i++) {
        peerModels.push_back(GCNModel(numFeatures));
    }

    DHTRing dht(peerNames, 100);
    MerkleTree merkleTree;
    FedAvg fedAvg;

    int rounds = 4;
    for (int r = 1; r <= rounds; r++) {
        string roundKey = "federated_round_" + to_string(r);
        string coordinator = dht.getCoordinatorForKey(roundKey);

        vector<string> weightSnapshots;
        double avgLoss = 0.0;

        for (size_t i = 0; i < peerModels.size(); i++) {
            double loss = peerModels[i].trainLocal(features, adj, peerTargets[i], 15, 0.05);
            avgLoss += loss;
            weightSnapshots.push_back(peerNames[i] + ":" + peerModels[i].serializeWeights());
        }
        avgLoss /= static_cast<double>(peerModels.size());

        string merkleRoot = merkleTree.computeRoot(weightSnapshots);

        vector<double> globalW;
        double globalBias = 0.0;
        fedAvg.aggregate(peerModels, globalW, globalBias);

        for (size_t i = 0; i < peerModels.size(); i++) {
            peerModels[i].w = globalW;
            peerModels[i].bias = globalBias;
        }

        cout << "Round " << r
             << " | DHT Coordinator: " << coordinator
             << " | Avg Loss: " << fixed << setprecision(4) << avgLoss
             << " | Merkle Root: " << merkleRoot << endl;
    }

    cout << "\nFinal Global Weights: w0 = " << peerModels[0].w[0]
         << ", w1 = " << peerModels[0].w[1]
         << ", bias = " << peerModels[0].bias << endl;

    return 0;
}