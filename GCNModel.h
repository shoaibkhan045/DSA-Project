#ifndef GCN_MODEL_H
#define GCN_MODEL_H

#include <string>
#include <vector>

class GCNModel {
public:
    int inputDim;
    int hiddenDim;

    // Layer 1 parameters: inputDim x hiddenDim
    std::vector<std::vector<double>> W1;
    std::vector<double> b1;

    // Layer 2 parameters: hiddenDim x 1 (binary node classification)
    std::vector<double> W2;
    double b2;

    GCNModel(int inputFeatures = 34, int hiddenUnits = 8);

    // Normalizes adjacency matrix with self-loops: D^(-1/2) * (A + I) * D^(-1/2)
    static std::vector<std::vector<double>> normalizeAdj(
        const std::vector<std::vector<double>>& adj
    );

    // Forward pass returning predicted probability for class 1 per node
    std::vector<double> predictProbs(
        const std::vector<std::vector<double>>& features,
        const std::vector<std::vector<double>>& adj
    ) const;

    // Trains locally using full-batch gradient descent on binary cross-entropy loss
    double trainLocal(
        const std::vector<std::vector<double>>& features,
        const std::vector<std::vector<double>>& adj,
        const std::vector<int>& labels,
        int epochs = 50,
        double lr = 0.05
    );

    // Returns classification accuracy in [0.0, 1.0]
    double evaluateAccuracy(
        const std::vector<std::vector<double>>& features,
        const std::vector<std::vector<double>>& adj,
        const std::vector<int>& labels
    ) const;

    // Helpers for chunked Merkle hashing & weighted FedAvg
    std::vector<double> getFlatWeights() const;
    void setFlatWeights(const std::vector<double>& flat);
    std::string serializeWeights() const;
};

#endif