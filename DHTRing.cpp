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
    if (peers.empty() || ringSize <= 0) {
        return "";
    }

    int keyPos = static_cast<int>(fnv1aHash(key) % static_cast<uint32_t>(ringSize));

    int bestIdx = 0;
    int bestDist = ringSize + 1;

    for (size_t i = 0; i < peers.size(); i++) {
        int dist = (peerPositions[i] - keyPos + ringSize) % ringSize;
        if (dist < bestDist) {
            bestDist = dist;
            bestIdx = static_cast<int>(i);
        }
    }

    return peers[bestIdx];
}

string DHTRing::getBackupCoordinatorForKey(const string& key) {
    if (peers.empty() || ringSize <= 0) {
        return "";
    }
    if (peers.size() == 1) {
        return peers[0];
    }

    string primary = getCoordinatorForKey(key);
    int primaryIdx = 0;
    for (size_t i = 0; i < peers.size(); i++) {
        if (peers[i] == primary) {
            primaryIdx = static_cast<int>(i);
            break;
        }
    }

    int primaryPos = peerPositions[primaryIdx];
    int backupIdx = -1;
    int bestClockwiseGap = ringSize + 1;

    for (size_t i = 0; i < peers.size(); i++) {
        if (static_cast<int>(i) == primaryIdx) {
            continue;
        }

        // Distance going clockwise from primaryPos to peerPositions[i]
        int gap = (peerPositions[i] - primaryPos + ringSize) % ringSize;
        if (gap == 0) {
            gap = ringSize; // Exact collision slot: place at the far end of the ring
        }

        if (gap < bestClockwiseGap) {
            bestClockwiseGap = gap;
            backupIdx = static_cast<int>(i);
        }
    }

    return (backupIdx >= 0) ? peers[backupIdx] : peers[primaryIdx];
}