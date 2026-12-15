#include <iostream>
#include <string>
#include <cstdint>
#include <iomanip>
using namespace std;

// ---------- the 64 constants (5C) ----------
const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

// ---------- helper functions (step 4 and 5B) ----------
uint32_t rotr(uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
}
uint32_t smallSigma0(uint32_t x) { return rotr(x, 7)  ^ rotr(x, 18) ^ (x >> 3); }
uint32_t smallSigma1(uint32_t x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); }
uint32_t bigSigma0(uint32_t x)   { return rotr(x, 2)  ^ rotr(x, 13) ^ rotr(x, 22); }
uint32_t bigSigma1(uint32_t x)   { return rotr(x, 6)  ^ rotr(x, 11) ^ rotr(x, 25); }
uint32_t ch(uint32_t x, uint32_t y, uint32_t z)  { return (x & y) ^ (~x & z); }
uint32_t maj(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); }

// prints 8 numbers on one line
void printState(uint32_t a, uint32_t b, uint32_t c, uint32_t d,
                uint32_t e, uint32_t f, uint32_t g, uint32_t h) {
    cout << hex << setfill('0')
         << setw(8) << a << " " << setw(8) << b << " "
         << setw(8) << c << " " << setw(8) << d << " "
         << setw(8) << e << " " << setw(8) << f << " "
         << setw(8) << g << " " << setw(8) << h << dec << endl;
}

int main() {
    string message = "abc";
    int len = message.length();

    // ---------- Step 3: padded block ----------
    unsigned char block[64];
    for (int i = 0; i < 64; i++) block[i] = 0;
    for (int i = 0; i < len; i++) block[i] = message[i];
    block[len] = 0x80;
    int bitLength = len * 8;
    block[63] = bitLength % 256;
    block[62] = bitLength / 256;

    // ---------- Step 4: 64 numbers ----------
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
        uint32_t b0 = block[i * 4];
        uint32_t b1 = block[i * 4 + 1];
        uint32_t b2 = block[i * 4 + 2];
        uint32_t b3 = block[i * 4 + 3];
        w[i] = (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
    }
    for (int i = 16; i < 64; i++) {
        w[i] = smallSigma1(w[i - 2]) + w[i - 7] + smallSigma0(w[i - 15]) + w[i - 16];
    }

    // ---------- Step 5A: the bowl and the 8 working copies ----------
    uint32_t H[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
    uint32_t a = H[0], b = H[1], c = H[2], d = H[3];
    uint32_t e = H[4], f = H[5], g = H[6], h = H[7];

    cout << "start:          ";
    printState(a, b, c, d, e, f, g, h);

    // ---------- Step 5D: the 64 rounds ----------
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + bigSigma1(e) + ch(e, f, g) + K[i] + w[i];
        uint32_t t2 = bigSigma0(a) + maj(a, b, c);

        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    cout << "after round 63:  ";
    printState(a, b, c, d, e, f, g, h);

    // ---------- Step 5E: add the working copies back into the bowl ----------
    H[0] = H[0] + a;
    H[1] = H[1] + b;
    H[2] = H[2] + c;
    H[3] = H[3] + d;
    H[4] = H[4] + e;
    H[5] = H[5] + f;
    H[6] = H[6] + g;
    H[7] = H[7] + h;

    cout << "bowl after 5E:   ";
    printState(H[0], H[1], H[2], H[3], H[4], H[5], H[6], H[7]);

    return 0;
}