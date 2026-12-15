// GCNModel.cpp
#include "GCNModel.h"
#include <sstream>
#include <iomanip>

using namespace std;

GCNModel::GCNModel(int numFeatures) {
    for (int f = 0; f < numFeatures; f++) {
        w.push_back(0.5);
    }
    bias = 0.0;
}

vector<vector<double>> GCNModel::aggregateNeighbors(
    const vector<vector<double>>& features,
    const vector<vector<int>>& adj
) {
    int numNodes = static_cast<int>(features.size());
    int numFeatures = static_cast<int>(features[0].size());

    vector<vector<double>> agg(numNodes, vector<double>(numFeatures, 0.0));

    for (int i = 0; i < numNodes; i++) {
        int count = 0;
        for (int j = 0; j < numNodes; j++) {
            if (i == j || adj[i][j] == 1) {
                for (int f = 0; f < numFeatures; f++) {
                    agg[i][f] += features[j][f];
                }
                count++;
            }
        }
        if (count > 0) {
            for (int f = 0; f < numFeatures; f++) {
                agg[i][f] /= static_cast<double>(count);
            }
        }
    }
    return agg;
}

double GCNModel::predictNode(const vector<double>& nodeAgg) {
    double z = bias;
    for (size_t f = 0; f < w.size(); f++) {
        z += nodeAgg[f] * w[f];
    }
    if (z < 0.0) {
        return 0.0;
    }
    return z;
}

double GCNModel::trainLocal(
    const vector<vector<double>>& features,
    const vector<vector<int>>& adj,
    const vector<double>& targets,
    int epochs,
    double lr
) {
    vector<vector<double>> agg = aggregateNeighbors(features, adj);
    int numNodes = static_cast<int>(features.size());
    double lastLoss = 0.0;

    for (int epoch = 0; epoch < epochs; epoch++) {
        double totalLoss = 0.0;
        vector<double> gradW(w.size(), 0.0);
        double gradBias = 0.0;

        for (int i = 0; i < numNodes; i++) {
            double rawZ = bias;
            for (size_t f = 0; f < w.size(); f++) {
                rawZ += agg[i][f] * w[f];
            }

            double pred = 0.0;
            if (rawZ > 0.0) {
                pred = rawZ;
            }

            double error = pred - targets[i];
            totalLoss += error * error;

            double reluGrad = 0.0;
            if (rawZ > 0.0) {
                reluGrad = 1.0;
            }

            double dLossDz = 2.0 * error * reluGrad;

            for (size_t f = 0; f < w.size(); f++) {
                gradW[f] += dLossDz * agg[i][f];
            }
            gradBias += dLossDz;
        }

        for (size_t f = 0; f < w.size(); f++) {
            w[f] -= lr * (gradW[f] / static_cast<double>(numNodes));
        }
        bias -= lr * (gradBias / static_cast<double>(numNodes));

        lastLoss = totalLoss / static_cast<double>(numNodes);
    }

    return lastLoss;
}

string GCNModel::serializeWeights() const {
    ostringstream oss;
    oss << fixed << setprecision(4);
    for (size_t i = 0; i < w.size(); i++) {
        oss << "w" << i << "=" << w[i] << ";";
    }
    oss << "b=" << bias;
    return oss.str();
}