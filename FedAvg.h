#ifndef FED_AVG_H
#define FED_AVG_H

#include "GCNModel.h"
#include <vector>

class FedAvg {
public:
    std::vector<double> aggregateFlat(
        const std::vector<GCNModel>& peerModels,
        const std::vector<int>& sampleCounts
    );
};

#endif