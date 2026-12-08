/*
 * Experiment 4 : Hamming Code Error Detection and Correction - RECEIVER
 * TCP port 5001. Start this FIRST, then run HammingSender.
 *
 * Compile : g++ HammingReceiver.cpp -o HammingReceiver -lws2_32
 * Run     : HammingReceiver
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

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (bind(server, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "bind() failed on port " << PORT << endl;
        return 1;
    }
    listen(server, 5);
    cout << "Hamming Receiver started. Waiting for sender on port " << PORT << " ..." << endl;

    sockaddr_in cli{};
    int cliLen = sizeof(cli);
    SOCKET s = accept(server, (sockaddr*)&cli, &cliLen);
    cout << "Connected to sender : " << inet_ntoa(cli.sin_addr) << endl;

    string line, message;
    while (recvLine(s, line)) {
        if (line == "EXIT") break;
        int n = (int)line.size();
        vector<int> code(n + 1); // 1-based
        for (int i = 0; i < n; i++) code[i + 1] = line[i] - '0';

        cout << "\n------------------------------------------\n";
        cout << "Received codeword        : " << line << "  (" << n << " bits)\n";

        int syndrome = 0;
        for (int p = 1; p <= n; p <<= 1) {
            int parity = 0;
            string covered;
            for (int pos = 1; pos <= n; pos++)
                if (pos & p) { parity ^= code[pos]; covered += to_string(pos) + " "; }
            covered.pop_back();
            cout << "Check P" << p << " (positions " << covered << ") = " << parity << "\n";
            if (parity != 0) syndrome += p;
        }

        string status;
        if (syndrome == 0) {
            status = "No error detected.";
        } else if (syndrome <= n) {
            status = "ERROR detected at bit position " + to_string(syndrome) + " -> corrected.";
            code[syndrome] ^= 1;
        } else {
            status = "Error detected (syndrome " + to_string(syndrome) + " out of range) - cannot correct.";
        }
        cout << "Syndrome                 : " << syndrome << "\n";
        cout << "Result                   : " << status << "\n";

        string corrected, data;
        for (int pos = 1; pos <= n; pos++) {
            corrected += char('0' + code[pos]);
            if (!isPowerOfTwo(pos)) data += char('0' + code[pos]);
        }
        char ch = (char)stoi(data, nullptr, 2);
        cout << "Corrected codeword       : " << corrected << "\n";
        cout << "Extracted data bits      : " << data << "  (" << data.size() << "-bit ASCII)\n";
        cout << "Decoded character        : '" << ch << "'" << endl;
        message += ch;

        sendLine(s, "ACK: syndrome=" + to_string(syndrome) + ", char='" + string(1, ch) + "'");
    }
    cout << "\nComplete message received : " << message << endl;
    closesocket(s);
    closesocket(server);
    WSACleanup();
    cout << "Receiver closed." << endl;
    return 0;
}
