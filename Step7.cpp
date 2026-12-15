#include <iostream>
#include <string>
#include <vector>
#include <cstdint>
using namespace std;

// ---------- the 64 constants ----------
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

// ---------- helper functions ----------
uint32_t rotr(uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
}

uint32_t smallSigma0(uint32_t x){ 
    return rotr(x, 7)  ^ rotr(x, 18) ^ (x >> 3);
}

uint32_t smallSigma1(uint32_t x){ 
    return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10);
}

uint32_t bigSigma0(uint32_t x){ 
    return rotr(x, 2)  ^ rotr(x, 13) ^ rotr(x, 22); 
}

uint32_t bigSigma1(uint32_t x){ 
    return rotr(x, 6)  ^ rotr(x, 11) ^ rotr(x, 25); 
}

uint32_t ch(uint32_t x, uint32_t y, uint32_t z){ 
    return (x & y) ^ (~x & z); 
}

uint32_t maj(uint32_t x, uint32_t y, uint32_t z){ 
    return (x & y) ^ (x & z) ^ (y & z); 
}

// ---------- Step 7B: grind ONE block of 64 boxes into the bowl H ----------
// (H is changed directly: arrays are passed as the original, not a copy)
void processBlock(uint32_t H[8], unsigned char block[64]) {
    // Step 4: 64 numbers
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

    // Step 5: copies, 64 rounds, add back
    uint32_t a = H[0], b = H[1], c = H[2], d = H[3];
    uint32_t e = H[4], f = H[5], g = H[6], h = H[7];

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

    H[0] = H[0] + a;
    H[1] = H[1] + b;
    H[2] = H[2] + c;
    H[3] = H[3] + d;
    H[4] = H[4] + e;
    H[5] = H[5] + f;
    H[6] = H[6] + g;
    H[7] = H[7] + h;
}

// ---------- SHA-256 of a message of ANY length ----------
string sha256(string message) {
    uint64_t messageLen = message.length();            // length in bytes

    // Step 7A: how long is the message after padding?
    // We need room for: message + 1 marker byte + 8 length bytes,
    // rounded UP to a multiple of 64.
    uint64_t paddedLen = ((messageLen + 1 + 8 + 63) / 64) * 64;
    uint64_t numBlocks = paddedLen / 64;

    // Build the padded message (a vector = a row of boxes that can be any size,
    // here all filled with 0 to start)
    vector<unsigned char> padded(paddedLen, 0);

    for (uint64_t i = 0; i < messageLen; i++) {
        padded[i] = message[i];
    }
    padded[messageLen] = 0x80;

    // length in BITS, written into the last 8 boxes (biggest part first)
    uint64_t bitLength = messageLen * 8;
    for (int i = 0; i < 8; i++) {
        padded[paddedLen - 1 - i] = (bitLength >> (8 * i)) & 0xFF;
    }

    // Step 7C: the bowl starts with the 8 fixed numbers...
    uint32_t H[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    // ...and every block of 64 boxes is ground into the SAME bowl, one after another
    for (uint64_t blockNumber = 0; blockNumber < numBlocks; blockNumber++) {
        unsigned char block[64];
        for (int i = 0; i < 64; i++) {
            block[i] = padded[blockNumber * 64 + i];
        }
        processBlock(H, block);
    }

    // Step 6A: turn the 8 numbers into one 64-character text
    const char* digits = "0123456789abcdef";
    string digest = "";
    for (int i = 0; i < 8; i++) {
        for (int shift = 28; shift >= 0; shift = shift - 4) {
            digest = digest + digits[(H[i] >> shift) & 0xF];
        }
    }
    return digest;
}

// ---------- automatic checker ----------
void check(string name, string message, string expected) {
    string got = sha256(message);
    if (got == expected) {
        cout << "[PASS] " << name << endl;
    } else {
        cout << "[FAIL] " << name << endl;
        cout << "       expected " << expected << endl;
        cout << "       got      " << got << endl;
    }
}

int main() {
    check("empty message", "",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    check("abc", "abc",
          "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    check("55 letters (still fits in one block)", string(55, 'a'),
          "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318");
    check("56 letters (needs 2 blocks)", string(56, 'a'),
          "b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a");
    check("64 letters (exactly one block of text)", string(64, 'a'),
          "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb");
    check("official 448-bit message (56 letters)",
          "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    check("official 896-bit message (112 letters)",
          "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu",
          "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1");
    check("one million letters 'a'", string(1000000, 'a'),
          "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

    return 0;
}