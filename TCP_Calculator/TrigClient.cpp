/*
 * Experiment 12 (b) : Trigonometric Calculator - TCP CLIENT
 * Start AFTER TrigServer.
 *
 * Compile : g++ TrigClient.cpp -o TrigClient -lws2_32
 * Run     : TrigClient               (asks for server IP)
 *           TrigClient 192.168.1.5
 */
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5013;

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
    cout << "Connected to trigonometry server " << ip << ":" << PORT << endl;

    const char* f[] = {"SIN", "COS", "TAN", "COSEC", "SEC", "COT", "ASIN", "ACOS", "ATAN"};
    while (true) {
        cout << "\n--- TRIGONOMETRIC CALCULATOR ---\n";
        cout << "1.sin  2.cos  3.tan  4.cosec  5.sec  6.cot  (angle in degrees)\n";
        cout << "7.sin^-1  8.cos^-1  9.tan^-1  (value -> answer in degrees)   10.Exit\n";
        cout << "Choice: ";
        string t;
        if (!getline(cin, t)) break;
        int ch = 0;
        try { ch = stoi(t); } catch (...) { ch = 0; }
        if (ch == 10) break;
        if (ch < 1 || ch > 9) { cout << "Invalid choice\n"; continue; }

        cout << (ch <= 6 ? "Enter angle in degrees: " : "Enter value: ");
        string v;
        getline(cin, v);

        string req = string(f[ch - 1]) + " " + v;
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
