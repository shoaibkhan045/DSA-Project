#include "FedAvg.h"

using namespace std;

vector<double> FedAvg::aggregateFlat(
    const vector<GCNModel>& peerModels,
    const vector<int>& sampleCounts
) {
    if (peerModels.empty()) {
        return {};
    }

    int numPeers = static_cast<int>(peerModels.size());
    vector<double> firstFlat = peerModels[0].getFlatWeights();
    size_t paramCount = firstFlat.size();

    vector<double> globalFlat(paramCount, 0.0);
    double totalWeight = 0.0;

    bool useWeights = (sampleCounts.size() == peerModels.size());

    for (int p = 0; p < numPeers; p++) {
        double weight = useWeights ? static_cast<double>(sampleCounts[p]) : 1.0;
        if (weight <= 0.0) {
            continue;
        }
        totalWeight += weight;

        vector<double> peerFlat = peerModels[p].getFlatWeights();
        for (size_t i = 0; i < paramCount; i++) {
            globalFlat[i] += weight * peerFlat[i];
        }
    }

    if (totalWeight <= 0.0) {
        return firstFlat;
    }

    for (size_t i = 0; i < paramCount; i++) {
        globalFlat[i] /= totalWeight;
    }

    return globalFlat;
}