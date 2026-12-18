#include "MerkleTree.h"
#include "HashUtils.h"
#include <iomanip>
#include <sstream>

using namespace std;

string MerkleTree::computeRoot(const vector<string>& leaves) {
    if (leaves.empty()) {
        return toHexString(fnv1aHash("EMPTY_TREE"));
    }

    vector<string> level;
    for (size_t i = 0; i < leaves.size(); i++) {
        level.push_back(toHexString(fnv1aHash(leaves[i])));
    }

    while (level.size() > 1) {
        if (level.size() % 2 == 1) {
            level.push_back(level.back());
        }

        vector<string> nextLevel;
        for (size_t i = 0; i < level.size(); i += 2) {
            string combined = level[i] + level[i + 1];
            nextLevel.push_back(toHexString(fnv1aHash(combined)));
        }
        level = nextLevel;
    }

    return level[0];
}

bool MerkleTree::verifySnapshot(
    const vector<string>& allSnapshots,
    size_t peerIndex,
    const string& candidateSnapshot,
    const string& expectedRoot
) {
    if (peerIndex >= allSnapshots.size()) {
        return false;
    }

    vector<string> trialSnapshots = allSnapshots;
    trialSnapshots[peerIndex] = candidateSnapshot;
    return computeRoot(trialSnapshots) == expectedRoot;
}

vector<string> MerkleTree::splitIntoChunks(
    const vector<double>& weights,
    double bias,
    size_t chunkSize
) const {
    if (chunkSize == 0) {
        chunkSize = 1;
    }

    vector<string> tokens;
    tokens.reserve(weights.size() + 1);

    for (size_t i = 0; i < weights.size(); i++) {
        ostringstream oss;
        oss << "w" << i << "=" << fixed << setprecision(6) << weights[i];
        tokens.push_back(oss.str());
    }

    ostringstream biasStream;
    biasStream << "bias=" << fixed << setprecision(6) << bias;
    tokens.push_back(biasStream.str());

    vector<string> chunks;
    for (size_t i = 0; i < tokens.size(); i += chunkSize) {
        string chunk;
        for (size_t j = i; j < tokens.size() && j < i + chunkSize; j++) {
            if (!chunk.empty()) {
                chunk += ";";
            }
            chunk += tokens[j];
        }
        chunks.push_back(chunk);
    }

    return chunks;
}

string MerkleTree::computeChunkedRoot(
    const vector<double>& weights,
    double bias,
    size_t chunkSize
) {
    vector<string> chunks = splitIntoChunks(weights, bias, chunkSize);
    return computeRoot(chunks);
}

bool MerkleTree::verifyChunkedUpdate(
    const vector<double>& receivedWeights,
    double receivedBias,
    const string& expectedRoot,
    size_t chunkSize
) {
    string recomputedRoot = computeChunkedRoot(receivedWeights, receivedBias, chunkSize);
    return recomputedRoot == expectedRoot;
}