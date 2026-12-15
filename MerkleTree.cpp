// MerkleTree.cpp
#include "MerkleTree.h"
#include "HashUtils.h"

using namespace std;

string MerkleTree::computeRoot(const vector<string>& leafDataList) {
    if (leafDataList.empty()) {
        return toHexString(0);
    }

    vector<string> currentLevel;
    for (size_t i = 0; i < leafDataList.size(); i++) {
        uint32_t h = fnv1aHash(leafDataList[i]);
        currentLevel.push_back(toHexString(h));
    }

    while (currentLevel.size() > 1) {
        vector<string> nextLevel;
        for (size_t i = 0; i < currentLevel.size(); i += 2) {
            string left = currentLevel[i];
            string right;
            if (i + 1 < currentLevel.size()) {
                right = currentLevel[i + 1];
            } else {
                right = currentLevel[i];
            }
            uint32_t combinedHash = fnv1aHash(left + right);
            nextLevel.push_back(toHexString(combinedHash));
        }
        currentLevel = nextLevel;
    }

    return currentLevel[0];
}