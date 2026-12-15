// DHTRing.cpp
#include "DHTRing.h"
#include "HashUtils.h"

using namespace std;

DHTRing::DHTRing(const vector<string>& peerList, int size) {
    ringSize = size;
    peers = peerList;

    for (size_t i = 0; i < peers.size(); i++) {
        int pos = static_cast<int>(fnv1aHash(peers[i]) % static_cast<uint32_t>(ringSize));
        peerPositions.push_back(pos);
    }
}

string DHTRing::getCoordinatorForKey(const string& key) {
    if (peers.empty()) {
        return "";
    }

    int keyPos = static_cast<int>(fnv1aHash(key) % static_cast<uint32_t>(ringSize));
    int bestIndex = -1;
    int bestPos = ringSize + 1;

    for (size_t i = 0; i < peers.size(); i++) {
        if (peerPositions[i] >= keyPos && peerPositions[i] < bestPos) {
            bestPos = peerPositions[i];
            bestIndex = static_cast<int>(i);
        }
    }

    // Wrap around the ring if no peer is at or after keyPos
    if (bestIndex == -1) {
        bestIndex = 0;
        bestPos = peerPositions[0];
        for (size_t i = 1; i < peers.size(); i++) {
            if (peerPositions[i] < bestPos) {
                bestPos = peerPositions[i];
                bestIndex = static_cast<int>(i);
            }
        }
    }

    return peers[bestIndex];
}