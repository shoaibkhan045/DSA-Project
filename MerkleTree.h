#ifndef MERKLE_TREE_H
#define MERKLE_TREE_H

#include <string>
#include <vector>

class MerkleTree {
public:
    std::string computeRoot(const std::vector<std::string>& leaves);

    bool verifySnapshot(
        const std::vector<std::string>& allSnapshots,
        size_t peerIndex,
        const std::string& candidateSnapshot,
        const std::string& expectedRoot
    );

    // Splits model parameters into chunks of `chunkSize` values
    std::vector<std::string> splitIntoChunks(
        const std::vector<double>& weights,
        double bias,
        size_t chunkSize = 4
    ) const;

    // Builds a Merkle tree over parameter chunks and returns the root hash
    std::string computeChunkedRoot(
        const std::vector<double>& weights,
        double bias,
        size_t chunkSize = 4
    );

    // Rebuilds the chunked Merkle root from received weights/bias and compares
    bool verifyChunkedUpdate(
        const std::vector<double>& receivedWeights,
        double receivedBias,
        const std::string& expectedRoot,
        size_t chunkSize = 4
    );
};

#endif