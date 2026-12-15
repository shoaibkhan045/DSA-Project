// GCNModel.h
#ifndef GCN_MODEL_H
#define GCN_MODEL_H

#include <vector>
#include <string>

class GCNModel {
public:
    std::vector<double> w;
    double bias;

    GCNModel(int numFeatures);

    std::vector<std::vector<double>> aggregateNeighbors(
        const std::vector<std::vector<double>>& features,
        const std::vector<std::vector<int>>& adj
    );

    double predictNode(const std::vector<double>& nodeAgg);

    double trainLocal(
        const std::vector<std::vector<double>>& features,
        const std::vector<std::vector<int>>& adj,
        const std::vector<double>& targets,
        int epochs,
        double lr
    );

    std::string serializeWeights() const;
};

#endif