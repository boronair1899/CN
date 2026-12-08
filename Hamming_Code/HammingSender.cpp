/*
 * Experiment 4 : Hamming Code Error Detection and Correction - SENDER
 * Start AFTER HammingReceiver.
 *
 * Compile : g++ HammingSender.cpp -o HammingSender -lws2_32
 * Run     : HammingSender               (asks for receiver IP)
 *           HammingSender 192.168.1.5
 */
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5001;

bool sendLine(SOCKET s, const string& line) {
    string t = line + "\n";
    return send(s, t.c_str(), (int)t.size(), 0) > 0;
}

bool recvLine(SOCKET s, string& line) {
    line.clear();
    char c;
    while (recv(s, &c, 1, 0) > 0) {
        if (c == '\n') return true;
        if (c != '\r') line += c;
    }
    return !line.empty();
}

bool isPowerOfTwo(int x) { return (x & (x - 1)) == 0; }

string encode(const string& data) {
    int m = (int)data.size(), r = 0;
    while ((1 << r) < m + r + 1) r++;
    int n = m + r;
    vector<int> code(n + 1, 0);

    int d = 0;
    for (int pos = 1; pos <= n; pos++)
        if (!isPowerOfTwo(pos)) code[pos] = data[d++] - '0';

    cout << "Number of parity bits r  : " << r << "   (2^r >= m + r + 1)\n";
    for (int p = 1; p <= n; p <<= 1) {
        int parity = 0;
        string covered;
        for (int pos = 1; pos <= n; pos++)
            if ((pos & p) && pos != p) { parity ^= code[pos]; covered += to_string(pos) + " "; }
        covered.pop_back();
        code[p] = parity;
        cout << "P" << p << " = XOR of positions " << covered << " = " << parity << "\n";
    }
    string out;
    for (int pos = 1; pos <= n; pos++) out += char('0' + code[pos]);
    return out;
}

string toBinary(int c, int bits) {
    string b;
    for (int i = bits - 1; i >= 0; i--) b += ((c >> i) & 1) ? '1' : '0';
    return b;
}

int readInt(const string& prompt) {
    cout << prompt;
    string t;
    getline(cin, t);
    try { return stoi(t); } catch (...) { return 0; }
}

int main(int argc, char** argv) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string ip = (argc > 1) ? argv[1] : "";
    if (ip.empty()) {
        cout << "Enter receiver IP (press Enter for 127.0.0.1): ";
        getline(cin, ip);
        if (ip.empty()) ip = "127.0.0.1";
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "connect() to " << ip << ":" << PORT << " failed." << endl;
        return 1;
    }
    cout << "Connected to receiver " << ip << ":" << PORT << endl;

    int bits = 0;
    while (bits != 7 && bits != 8) bits = readInt("Use 7-bit or 8-bit ASCII? (7/8): ");

    while (true) {
        cout << "\nEnter a single character to send (or 'exit'): ";
        string input;
        if (!getline(cin, input)) break;
        if (!input.empty() && input.back() == '\r') input.pop_back();
        if (input == "exit" || input == "EXIT") break;
        if (input.size() != 1) { cout << "Please enter exactly ONE character.\n"; continue; }
        int c = (unsigned char)input[0];
        if (c >= (1 << bits)) { cout << "Character does not fit in " << bits << " bits.\n"; continue; }

        string data = toBinary(c, bits);
        cout << "Character '" << input[0] << "'  ASCII = " << c << "  Binary (" << bits << " bit) = " << data << "\n";
        string code = encode(data);
        cout << "Hamming codeword         : " << code << "  (" << code.size() << " bits)\n";

        int pos = readInt("Enter bit position (1-" + to_string(code.size()) + ") to introduce an error, 0 for no error: ");
        if (pos >= 1 && pos <= (int)code.size()) {
            code[pos - 1] = (code[pos - 1] == '0') ? '1' : '0';
            cout << "Bit " << pos << " flipped. Transmitted codeword: " << code << "\n";
        } else {
            cout << "No error introduced. Transmitted codeword: " << code << "\n";
        }
        sendLine(s, code);
        string reply;
        recvLine(s, reply);
        cout << "Receiver replied -> " << reply << endl;
    }
    sendLine(s, "EXIT");
    closesocket(s);
    WSACleanup();
    cout << "Sender closed." << endl;
    return 0;
}
