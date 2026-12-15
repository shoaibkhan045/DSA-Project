// DHTRing.h
#ifndef DHT_RING_H
#define DHT_RING_H

#include <string>
#include <vector>

class DHTRing {
private:
    int ringSize;
    std::vector<std::string> peers;
    std::vector<int> peerPositions;

public:
    DHTRing(const std::vector<std::string>& peerList, int size = 100);
    std::string getCoordinatorForKey(const std::string& key);
};

#endif