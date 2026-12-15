#include <iostream>
#include <string>
#include <cstdint>
#include <iomanip>
using namespace std;

// ---------- helper functions ----------
uint32_t rotr(uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
}

uint32_t smallSigma0(uint32_t x) {
    return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3);
}

uint32_t smallSigma1(uint32_t x) {
    return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10);
}

int main() {
    string message = "abc";
    int len = message.length();

    if (len > 55) {
        cout << "Message too long for one block (max 55)" << endl;
        return 1;
    }

    // ---------- Step 3: build the padded block (64 boxes) ----------
    unsigned char block[64];

    for (int i = 0; i < 64; i++) {
        block[i] = 0;
    }
    for (int i = 0; i < len; i++) {
        block[i] = message[i];
    }
    block[len] = 0x80;

    int bitLength = len * 8;
    block[63] = bitLength % 256;
    block[62] = bitLength / 256;

    // ---------- Step 4A: glue 4 boxes into 1 number (first 16 numbers) ----------
    uint32_t w[64];

    for (int i = 0; i < 16; i++) {
        uint32_t b0 = block[i * 4];
        uint32_t b1 = block[i * 4 + 1];
        uint32_t b2 = block[i * 4 + 2];
        uint32_t b3 = block[i * 4 + 3];

        w[i] = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
    }

    // ---------- Step 4B: stretch 16 numbers into 64 ----------
    for (int i = 16; i < 64; i++) {
        w[i] = smallSigma1(w[i - 2]) + w[i - 7] + smallSigma0(w[i - 15]) + w[i - 16];
    }

    // ---------- Print all 64 numbers ----------
    for (int i = 0; i < 64; i++) {
        cout << "w[" << setw(2) << setfill(' ') << i << "] = "
             << hex << setw(8) << setfill('0') << w[i] << dec << endl;
    }

    return 0;
}