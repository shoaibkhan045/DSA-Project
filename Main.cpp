#include "DHTRing.h"
#include "FedAvg.h"
#include "GCNModel.h"
#include "Graph.h"
#include "MerkleTree.h"

#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

int main() {
    // 1. Load Zachary's Karate Club (34 nodes, 78 edges, one-hot features)
    Graph graph;
    const int numPeers = 3;
    const int inputDim = graph.numNodes; // 34 one-hot identity features
    const int hiddenDim = 8;
    const int rounds = 10;
    const int localEpochs = 40;
    const double learningRate = 0.15;
    const size_t merkleChunkSize = 4;

    cout << "============================================================" << endl;
    cout << " Federated 2-Layer GCN with DHT & Chunked Merkle Verification" << endl;
    cout << "============================================================" << endl;
    cout << "Dataset: Zachary's Karate Club | Nodes: " << graph.numNodes
         << " | Edges: " << graph.numEdges << endl;

    // 2. Partition graph across 3 peers (~12, 11, 11 nodes each)
    vector<PeerPartition> partitions = graph.partitionGraph(numPeers);
    vector<string> peerNames = {"Peer_1", "Peer_2", "Peer_3"};

    cout << "Graph Partitions: ";
    for (int i = 0; i < numPeers; i++) {
        cout << peerNames[i] << "=" << partitions[i].globalNodeIds.size() << " nodes";
        if (i < numPeers - 1) cout << ", ";
    }
    cout << "\n\n";

    // 3. Initialize DHT ring, Merkle tree, FedAvg, and Federated peer models
    DHTRing dht(peerNames, 100);
    MerkleTree merkleTree;
    FedAvg fedAvg;

    vector<GCNModel> peerModels;
    vector<GCNModel> localOnlyModels;
    for (int i = 0; i < numPeers; i++) {
        peerModels.push_back(GCNModel(inputDim, hiddenDim));
        localOnlyModels.push_back(GCNModel(inputDim, hiddenDim));
    }

    // 4. Federated Training Rounds
    cout << "--- Federated Training (" << rounds << " Rounds) ---" << endl;
    double finalFedAcc = 0.0;

    for (int r = 1; r <= rounds; r++) {
        string roundKey = "federated_round_" + to_string(r);
        string coordinator = dht.getCoordinatorForKey(roundKey);
        string backup = dht.getBackupCoordinatorForKey(roundKey);

        double avgLoss = 0.0;
        vector<GCNModel> trustedModels;
        vector<int> trustedCounts;
        int acceptedCount = 0;
        int rejectedCount = 0;

        for (int i = 0; i < numPeers; i++) {
            double loss = peerModels[i].trainLocal(
                partitions[i].features,
                partitions[i].adj,
                partitions[i].labels,
                localEpochs,
                learningRate
            );
            avgLoss += loss;

            // Peer flattens weights and computes chunked Merkle root
            vector<double> sentWeights = peerModels[i].getFlatWeights();
            double sentBias = peerModels[i].b2;
            string senderRoot = merkleTree.computeChunkedRoot(
                sentWeights,
                sentBias,
                merkleChunkSize
            );

            // Simulate tampering with Peer_2's update in Round 2
            vector<double> receivedWeights = sentWeights;
            double receivedBias = sentBias;
            if (r == 2 && i == 1 && !receivedWeights.empty()) {
                receivedWeights[0] += 9.9999;
            }

            // Aggregator rebuilds chunked Merkle tree and verifies integrity
            bool isValid = merkleTree.verifyChunkedUpdate(
                receivedWeights,
                receivedBias,
                senderRoot,
                merkleChunkSize
            );

            if (isValid) {
                acceptedCount++;
                trustedModels.push_back(peerModels[i]);
                trustedCounts.push_back(static_cast<int>(partitions[i].globalNodeIds.size()));
            } else {
                rejectedCount++;
                cout << "  [ALERT] Tamper detected on " << peerNames[i]
                     << " in Round " << r << " -> update REJECTED!" << endl;
            }
        }
        avgLoss /= static_cast<double>(numPeers);

        // Weighted FedAvg across accepted peers, then broadcast global weights
        if (!trustedModels.empty()) {
            vector<double> globalFlat = fedAvg.aggregateFlat(trustedModels, trustedCounts);
            for (int i = 0; i < numPeers; i++) {
                peerModels[i].setFlatWeights(globalFlat);
            }
        }

        finalFedAcc = peerModels[0].evaluateAccuracy(
            graph.features,
            graph.adjMatrix,
            graph.labels
        );

        cout << "Round " << setw(2) << r
             << " | Aggregator: " << coordinator
             << " (Backup: " << backup << ")"
             << " | Accepted: " << acceptedCount
             << " | Rejected: " << rejectedCount
             << " | Avg Loss: " << fixed << setprecision(4) << avgLoss
             << " | Global Acc: " << setprecision(2) << (finalFedAcc * 100.0) << "%"
             << endl;
    }

    // 5. Centralized Baseline (single model trained on full 34-node graph)
    GCNModel centralizedModel(inputDim, hiddenDim);
    centralizedModel.trainLocal(
        graph.features,
        graph.adjMatrix,
        graph.labels,
        rounds * localEpochs,
        learningRate
    );
    double centralizedAcc = centralizedModel.evaluateAccuracy(
        graph.features,
        graph.adjMatrix,
        graph.labels
    );

    // 6. Local-Only Baseline (3 isolated peers, no FedAvg)
    double avgLocalOnlyAcc = 0.0;
    for (int i = 0; i < numPeers; i++) {
        localOnlyModels[i].trainLocal(
            partitions[i].features,
            partitions[i].adj,
            partitions[i].labels,
            rounds * localEpochs,
            learningRate
        );
        double acc = localOnlyModels[i].evaluateAccuracy(
            graph.features,
            graph.adjMatrix,
            graph.labels
        );
        avgLocalOnlyAcc += acc;
    }
    avgLocalOnlyAcc /= static_cast<double>(numPeers);

    // 7. Print Final Comparison Summary
    cout << "\n============================================================" << endl;
    cout << " Final Accuracy Comparison (Full 34-Node Karate Club Graph)" << endl;
    cout << "============================================================" << endl;
    cout << left << setw(30) << "Approach" << "Accuracy" << endl;
    cout << "------------------------------------------------------------" << endl;
    cout << left << setw(30) << "Centralized (Full Graph)"
         << fixed << setprecision(2) << (centralizedAcc * 100.0) << "%" << endl;
    cout << left << setw(30) << "Federated (DHT+Merkle+FedAvg)"
         << fixed << setprecision(2) << (finalFedAcc * 100.0) << "%" << endl;
    cout << left << setw(30) << "Local-Only (Avg Isolated)"
         << fixed << setprecision(2) << (avgLocalOnlyAcc * 100.0) << "%" << endl;
    cout << "============================================================" << endl;

    return 0;
}