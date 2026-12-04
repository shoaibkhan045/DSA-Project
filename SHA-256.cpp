#include <iostream>
#include <string>
#include <vector>
#include <cstdint>
#include <stdexcept>
using namespace std;

// A SHA-256 fingerprint is 32 bytes (256 bits).
// "Hash" is just a nickname for a row of bytes.
typedef vector<unsigned char> Hash;

// ============================================================
//  The 64 fixed constants (one for each round)
// ============================================================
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

// ============================================================
//  The small tools (the same ones you built in steps 2, 4, 5B)
// ============================================================
uint32_t rotr(uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
}
uint32_t smallSigma0(uint32_t x) { return rotr(x, 7)  ^ rotr(x, 18) ^ (x >> 3); }
uint32_t smallSigma1(uint32_t x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); }
uint32_t bigSigma0(uint32_t x)   { return rotr(x, 2)  ^ rotr(x, 13) ^ rotr(x, 22); }
uint32_t bigSigma1(uint32_t x)   { return rotr(x, 6)  ^ rotr(x, 11) ^ rotr(x, 25); }
uint32_t ch(uint32_t x, uint32_t y, uint32_t z)  { return (x & y) ^ (~x & z); }
uint32_t maj(uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); }

// ============================================================
//  class Sha256  (one object = one grinding machine)
//
//  How to use it:
//      Sha256 s;
//      s.update("hello ");        // you can call update() many times
//      s.update("world");
//      Hash h = s.finalize();     // the 32 raw bytes
//      cout << Sha256::toHex(h);  // the 64-character text
// ============================================================
class Sha256 {
public:

    // The constructor runs automatically when you write:  Sha256 s;
    Sha256() {
        reset();
    }

    // Put the machine back to a clean start
    void reset() {
        H_[0] = 0x6a09e667;
        H_[1] = 0xbb67ae85;
        H_[2] = 0x3c6ef372;
        H_[3] = 0xa54ff53a;
        H_[4] = 0x510e527f;
        H_[5] = 0x9b05688c;
        H_[6] = 0x1f83d9ab;
        H_[7] = 0x5be0cd19;

        bufferLen_  = 0;       // the envelope is empty
        totalBytes_ = 0;       // nothing has been fed yet
        finalized_  = false;   // the machine is still open
    }

    // Feed more text (you can call this as many times as you like)
    void update(string text) {
        if (finalized_) {
            // "throw" stops the program with an error message
            throw logic_error("update() after finalize(); call reset() first");
        }
        int len = text.length();
        totalBytes_ = totalBytes_ + len;

        for (int i = 0; i < len; i++) {
            addByte(text[i]);
        }
    }

    // Feed more raw bytes (same thing, but for bytes instead of text)
    void update(Hash data) {
        if (finalized_) {
            throw logic_error("update() after finalize(); call reset() first");
        }
        int len = data.size();
        totalBytes_ = totalBytes_ + len;

        for (int i = 0; i < len; i++) {
            addByte(data[i]);
        }
    }

    // Finish: add the padding, grind the last block(s), return the fingerprint
    Hash finalize() {
        if (finalized_) {
            throw logic_error("finalize() called twice; call reset() first");
        }
        finalized_ = true;

        // The length of the message in BITS (we need it for the padding)
        uint64_t bitLength = totalBytes_ * 8;

        // 1. The 0x80 marker goes right after the data
        buffer_[bufferLen_] = 0x80;
        bufferLen_ = bufferLen_ + 1;

        // 2. If there is no room left for the 8 length bytes,
        //    fill this envelope with zeros, grind it, and start a new one
        if (bufferLen_ > 56) {
            while (bufferLen_ < 64) {
                buffer_[bufferLen_] = 0;
                bufferLen_ = bufferLen_ + 1;
            }
            processBlock(buffer_);
            bufferLen_ = 0;
        }

        // 3. Fill with zeros up to box number 56
        while (bufferLen_ < 56) {
            buffer_[bufferLen_] = 0;
            bufferLen_ = bufferLen_ + 1;
        }

        // 4. Write the length in bits into the last 8 boxes (biggest part first)
        //    (the same slide-and-keep-8-bits trick as in step 3)
        for (int i = 0; i < 8; i++) {
            buffer_[56 + i] = (bitLength >> (56 - 8 * i)) & 0xFF;
        }
        processBlock(buffer_);

        // 5. Turn the 8 bowl numbers into 32 bytes
        //    (each number is cut into 4 bytes, biggest part first)
        Hash result(32);
        for (int i = 0; i < 8; i++) {
            result[i * 4]     = (H_[i] >> 24) & 0xFF;
            result[i * 4 + 1] = (H_[i] >> 16) & 0xFF;
            result[i * 4 + 2] = (H_[i] >> 8)  & 0xFF;
            result[i * 4 + 3] =  H_[i]        & 0xFF;
        }
        return result;
    }

    // "static" means: you can call these WITHOUT making an object first,
    // like this:  Sha256::hash("abc")   and   Sha256::toHex(h)

    // Hash a whole text in one call
    static Hash hash(string text) {
        Sha256 s;
        s.update(text);
        return s.finalize();
    }

    // Turn the 32 raw bytes into 64 hex characters (for printing / comparing)
    static string toHex(Hash h) {
        const char* digits = "0123456789abcdef";
        string text = "";
        for (int i = 0; i < 32; i++) {
            text = text + digits[h[i] >> 4];      // first hex digit of this byte
            text = text + digits[h[i] & 0x0F];    // second hex digit of this byte
        }
        return text;
    }

private:

    // Put ONE byte into the envelope. When the envelope is full, grind it.
    void addByte(unsigned char b) {
        buffer_[bufferLen_] = b;
        bufferLen_ = bufferLen_ + 1;

        if (bufferLen_ == 64) {
            processBlock(buffer_);
            bufferLen_ = 0;
        }
    }

    // Grind exactly 64 bytes into the bowl H_ (your steps 4 and 5)
    void processBlock(unsigned char block[64]) {

        // Step 4: make the 64 numbers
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

        // Step 5A: 8 working copies of the bowl
        uint32_t a = H_[0];
        uint32_t b = H_[1];
        uint32_t c = H_[2];
        uint32_t d = H_[3];
        uint32_t e = H_[4];
        uint32_t f = H_[5];
        uint32_t g = H_[6];
        uint32_t h = H_[7];

        // Step 5D: the 64 rounds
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

        // Step 5E: add the copies back into the bowl
        H_[0] = H_[0] + a;
        H_[1] = H_[1] + b;
        H_[2] = H_[2] + c;
        H_[3] = H_[3] + d;
        H_[4] = H_[4] + e;
        H_[5] = H_[5] + f;
        H_[6] = H_[6] + g;
        H_[7] = H_[7] + h;
    }

    // ---- the data inside every Sha256 object ----
    uint32_t      H_[8];        // the bowl (8 numbers)
    unsigned char buffer_[64];  // the envelope that is being filled
    int           bufferLen_;   // how many bytes are in the envelope right now
    uint64_t      totalBytes_;  // total bytes fed so far (needed for the padding)
    bool          finalized_;   // true after finalize()
};

// ============================================================
//  Tests
// ============================================================
int passed = 0;
int failed = 0;

void check(string name, bool ok) {
    if (ok) {
        passed = passed + 1;
        cout << "[PASS] " << name << endl;
    } else {
        failed = failed + 1;
        cout << "[FAIL] " << name << endl;
    }
}

void checkHash(string name, string message, string expectedHex) {
    string got = Sha256::toHex(Sha256::hash(message));
    check(name, got == expectedHex);
    if (got != expectedHex) {
        cout << "       expected " << expectedHex << endl;
        cout << "       got      " << got << endl;
    }
}

// Hash a message by feeding it in pieces of 'chunk' letters
string hashInChunks(string message, int chunk) {
    Sha256 s;
    int total = message.length();
    int pos = 0;
    while (pos < total) {
        s.update(message.substr(pos, chunk));   // substr = cut out a piece
        pos = pos + chunk;
    }
    return Sha256::toHex(s.finalize());
}

int main() {
    cout << "--- official test messages ---" << endl;
    checkHash("empty message", "",
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    checkHash("abc", "abc",
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    checkHash("448-bit message (56 letters, forces an extra block)",
        "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
    checkHash("896-bit message (112 letters)",
        "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu",
        "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1");
    checkHash("one million letters 'a'", string(1000000, 'a'),
        "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

    cout << endl << "--- padding edge cases (lengths around the block boundary) ---" << endl;
    checkHash("55 letters", string(55, 'a'),
        "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318");
    checkHash("56 letters", string(56, 'a'),
        "b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a");
    checkHash("63 letters", string(63, 'a'),
        "7d3e74a05d7db15bce4ad9ec0658ea98e3f06eeecf16b4c6fff2da457ddc2f34");
    checkHash("64 letters", string(64, 'a'),
        "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb");

    cout << endl << "--- streaming: any piece size must give the same answer ---" << endl;
    {
        // make a 1000-letter message that is not just one repeated letter
        string message(1000, 'x');
        for (int i = 0; i < 1000; i++) {
            message[i] = 'a' + (i * 7) % 26;
        }
        string oneShot = Sha256::toHex(Sha256::hash(message));

        bool allSame = true;
        int sizes[8] = {1, 3, 7, 63, 64, 65, 500, 1000};
        for (int k = 0; k < 8; k++) {
            if (hashInChunks(message, sizes[k]) != oneShot) {
                allSame = false;
            }
        }
        check("1000 letters fed in pieces of 1, 3, 7, 63, 64, 65, 500, 1000", allSame);
    }

    cout << endl << "--- object behaviour ---" << endl;
    {
        Sha256 s;
        s.update("abc");
        s.finalize();

        // try to feed more after finalize: this should cause an error
        bool gotError = false;
        try {
            s.update("more");
        } catch (logic_error&) {
            gotError = true;
        }
        check("update() after finalize() gives an error", gotError);

        s.reset();
        s.update("abc");
        check("reset() lets the object be reused",
              Sha256::toHex(s.finalize()) ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    }
    {
        // Change ONE bit of the input and count how many output bits change
        string text1 = "federated graph neural network";
        string text2 = text1;
        text2[0] = text2[0] ^ 0x01;          // flip one bit of the first letter

        Hash a = Sha256::hash(text1);
        Hash b = Sha256::hash(text2);

        int diff = 0;
        for (int i = 0; i < 32; i++) {
            int x = a[i] ^ b[i];             // bits that differ in this byte
            for (int bit = 0; bit < 8; bit++) {
                if ((x >> bit) & 1) {
                    diff = diff + 1;
                }
            }
        }
        cout << "       (flipping 1 input bit changed " << diff << " of 256 output bits)" << endl;
        check("avalanche: about half of the output bits change", diff > 90 && diff < 166);
    }

    cout << endl << passed << " passed, " << failed << " failed" << endl;
    if (failed == 0) {
        return 0;
    }
    return 1;
}