// FedAvg.cpp
#include "FedAvg.h"

using namespace std;

void FedAvg::aggregate(
    const vector<GCNModel>& peerModels,
    vector<double>& globalW,
    double& globalBias
) {
    if (peerModels.empty()) {
        return;
    }

    int numPeers = static_cast<int>(peerModels.size());
    int numFeatures = static_cast<int>(peerModels[0].w.size());

    globalW.assign(numFeatures, 0.0);
    globalBias = 0.0;

    for (int p = 0; p < numPeers; p++) {
        for (int f = 0; f < numFeatures; f++) {
            globalW[f] += peerModels[p].w[f];
        }
        globalBias += peerModels[p].bias;
    }

    for (int f = 0; f < numFeatures; f++) {
        globalW[f] /= static_cast<double>(numPeers);
    }
    globalBias /= static_cast<double>(numPeers);
}