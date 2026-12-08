/*
 * Experiment 11 (a) : Say Hello to each other - TCP CLIENT
 * Start AFTER HelloServer.
 *
 * Compile : g++ HelloClient.cpp -o HelloClient -lws2_32
 * Run     : HelloClient               (asks for server IP)
 *           HelloClient 192.168.1.5
 */
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5010;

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
        cout << "connect() failed - is the server running?" << endl;
        return 1;
    }
    cout << "Connected to server " << ip << ":" << PORT << endl;

    char host[256] = "client";
    gethostname(host, sizeof(host));
    string hello = string("Hello Server! This is client ") + host;
    sendLine(s, hello);
    cout << "Sent        : " << hello << endl;

    string reply;
    recvLine(s, reply);
    cout << "Server says : " << reply << endl;

    cout << "\n(You can keep chatting. Type 'bye' to end.)" << endl;
    while (true) {
        cout << "Client : ";
        string m;
        if (!getline(cin, m)) break;
        sendLine(s, m);
        if (m == "bye" || m == "BYE") break;
        string r;
        if (!recvLine(s, r)) break;
        cout << "Server : " << r << endl;
        if (r == "bye" || r == "BYE") break;
    }

    closesocket(s);
    WSACleanup();
    cout << "Connection closed." << endl;
    return 0;
}
