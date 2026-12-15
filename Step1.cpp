#include <iostream>
#include <bitset>
using namespace std;

int main() {
    unsigned int a = 12;   // 0101
    unsigned int b = 14;   // 0011

    cout << "a      = " << bitset<8>(a)      << "  (" << a      << ")" << endl;
    cout << "b      = " << bitset<8>(b)      << "  (" << b      << ")" << endl;
    cout << "a & b  = " << bitset<8>(a & b)  << "  (" << (a & b)  << ")" << endl;
    cout << "a | b  = " << bitset<8>(a | b)  << "  (" << (a | b)  << ")" << endl;
    cout << "a ^ b  = " << bitset<8>(a ^ b)  << "  (" << (a ^ b)  << ")" << endl;
    cout << "a << 1 = " << bitset<8>(a << 1) << "  (" << (a << 1) << ")" << endl;
    cout << "a >> 1 = " << bitset<8>(a >> 1) << "  (" << (a >> 1) << ")" << endl;

    return 0;
}