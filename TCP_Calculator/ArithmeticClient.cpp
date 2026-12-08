/*
 * Experiment 12 (a) : Arithmetic Calculator - TCP CLIENT
 * Start AFTER ArithmeticServer.
 *
 * Compile : g++ ArithmeticClient.cpp -o ArithmeticClient -lws2_32
 * Run     : ArithmeticClient               (asks for server IP)
 *           ArithmeticClient 192.168.1.5
 */
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5012;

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

int main(int argc, char** argv) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string ip = (argc > 1) ? argv[1] : "";
    if (ip.empty()) {
        cout << "Enter server IP (press Enter for 127.0.0.1): ";
        getline(cin, ip);
        if (ip.empty()) ip = "127.0.0.1";
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "connect() failed." << endl;
        return 1;
    }
    cout << "Connected to calculator server " << ip << ":" << PORT << endl;

    const char* ops[] = {"ADD", "SUB", "MUL", "DIV", "MOD", "POW"};
    while (true) {
        cout << "\n--- ARITHMETIC CALCULATOR ---\n";
        cout << "1.Add  2.Subtract  3.Multiply  4.Divide  5.Modulus  6.Power  7.Exit\n";
        cout << "Choice: ";
        string t;
        if (!getline(cin, t)) break;
        int ch = 0;
        try { ch = stoi(t); } catch (...) { ch = 0; }
        if (ch == 7) break;
        if (ch < 1 || ch > 6) { cout << "Invalid choice\n"; continue; }

        string a, b;
        cout << "Enter first number : ";
        getline(cin, a);
        cout << "Enter second number: ";
        getline(cin, b);

        string req = string(ops[ch - 1]) + " " + a + " " + b;
        sendLine(s, req);
        string res;
        recvLine(s, res);
        cout << "Sent to server : " << req << "\n";
        cout << "Server answer  : " << res << endl;
    }

    sendLine(s, "EXIT");
    closesocket(s);
    WSACleanup();
    cout << "Disconnected." << endl;
    return 0;
}
