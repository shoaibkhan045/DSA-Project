// HashUtils.cpp
#include "HashUtils.h"
#include <sstream>
#include <iomanip>

using namespace std;

// Simple hash for learning/demo purposes (use SHA-256 in real systems)
uint32_t fnv1aHash(const string& text) {
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < text.size(); i++) {
        hash ^= static_cast<unsigned char>(text[i]);
        hash *= 16777619u;
    }
    return hash;
}

string toHexString(uint32_t value) {
    ostringstream oss;
    oss << hex << setfill('0') << setw(8) << value;
    return oss.str();
}