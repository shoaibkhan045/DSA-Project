// FedAvg.h
#ifndef FED_AVG_H
#define FED_AVG_H

#include <vector>
#include "GCNModel.h"

class FedAvg {
public:
    void aggregate(
        const std::vector<GCNModel>& peerModels,
        std::vector<double>& globalW,
        double& globalBias
    );
};

#endif