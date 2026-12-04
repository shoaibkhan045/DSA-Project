#include <iostream>
#include "sha256.h"
using namespace std;

// Hash two hashes joined together -> one new hash
Hash combine(Hash left, Hash right) {
    Sha256 s;
    s.update(left);      // the 32 raw bytes of the left hash
    s.update(right);     // then the 32 raw bytes of the right hash
    return s.finalize();
}

// first 8 hex characters of a hash (enough to compare by eye)
string shortHex(Hash h) {
    return Sha256::toHex(h).substr(0, 8);
}

void showTree(string title, string data[4]) {
    // leaves: hash every piece of data
    Hash leaf[4];
    for (int i = 0; i < 4; i++) {
        leaf[i] = Sha256::hash(data[i]);
    }

    // parents: combine pairs of leaves
    Hash parent0 = combine(leaf[0], leaf[1]);
    Hash parent1 = combine(leaf[2], leaf[3]);

    // root: combine the two parents
    Hash root = combine(parent0, parent1);

    cout << title << endl;
    for (int i = 0; i < 4; i++) {
        cout << "   leaf " << i << "   = " << shortHex(leaf[i]) << "   (hash of \"" << data[i] << "\")" << endl;
    }
    cout << "   parent 0 = " << shortHex(parent0) << endl;
    cout << "   parent 1 = " << shortHex(parent1) << endl;
    cout << "   ROOT     = " << shortHex(root) << endl;
    cout << endl;
}

int main() {
    string data[4] = {"chunk0", "chunk1", "chunk2", "chunk3"};
    showTree("Original data:", data);

    data[1] = "chunkX";                    // change ONE piece
    showTree("After changing chunk1 to chunkX:", data);

    return 0;
}