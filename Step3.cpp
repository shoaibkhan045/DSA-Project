#include <iostream>
#include <string>
#include <iomanip>      // CHANGE 1: needed to print in hex
using namespace std;

int main() {
    string message = "hello";
    int len = message.length();

    if (len > 55) {     // CHANGE 2: limit is now 55
        cout << "Message too long for one block (max 55)" << endl;
        return 1;
    }

    unsigned char block[64];

    // Move 1: fill all 64 boxes with 0
    for (int i = 0; i < 64; i++) {
        block[i] = 0;
    }

    // Move 2: copy the message letters into the first boxes
    for (int i = 0; i < len; i++) {
        block[i] = message[i];
    }

    // Move 3: marker right after the message
    block[len] = 0x80;

    // Move 4: length in bits, split over the last two boxes   // CHANGE 3
    int bitLength = len * 8;
    block[63] = bitLength % 256;
    block[62] = bitLength / 256;

    // Print all 64 boxes in hex, 8 per row
    for (int i = 0; i < 64; i++) {
        cout << hex << setw(2) << setfill('0') << (int)block[i] << " ";
        if ((i + 1) % 8 == 0) {
            cout << endl;
        }
    }

    return 0;
}