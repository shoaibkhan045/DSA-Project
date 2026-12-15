// MerkleTree.h
#ifndef MERKLE_TREE_H
#define MERKLE_TREE_H

#include <string>
#include <vector>

class MerkleTree {
public:
    std::string computeRoot(const std::vector<std::string>& leafDataList);
};

#endif