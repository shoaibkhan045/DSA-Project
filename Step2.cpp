#include <iostream>
#include <bitset>
#include <cstdint>
using namespace std;

int main() {
    // ---------- Idea A: wrap-around ----------
    uint32_t big = 4294967295;      // the biggest 32-bit number
    cout << "big      = " << big << endl;
    cout << "big + 1  = " << big + 1 << "   (wrapped to 0)" << endl;
    cout << endl;

    // ---------- Idea B: rotate right ----------
    uint32_t x = 13;
    int n = 1;

    uint32_t shifted = x >> n;                  // plain shift (loses bits)
    uint32_t rotated = (x >> n) | (x << (32 - n));  // rotate (keeps bits)

    cout << "x             = " << bitset<32>(x)       << endl;
    cout << "x >> 1        = " << bitset<32>(shifted) << "   (last bit lost)" << endl;
    cout << "rotate right  = " << bitset<32>(rotated) << "   (last bit came back on the left)" << endl;

    return 0;
}