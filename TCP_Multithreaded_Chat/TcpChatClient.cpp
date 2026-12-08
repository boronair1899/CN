/*
 * Experiment 19 : Multithreaded Chat Application using TCP - CLIENT
 * Run multiple copies in separate terminals. Start AFTER TcpChatServer.
 *
 * Compile : g++ TcpChatClient.cpp -o TcpChatClient -lws2_32
 * Run     : TcpChatClient               (asks for server IP)
 *           TcpChatClient 192.168.1.5
 */
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5020;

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

void receiver(SOCKET sock) {
    string msg;
    while (recvLine(sock, msg)) cout << msg << endl;
    cout << "Disconnected from server." << endl;
    exit(0);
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

    cout << "Enter your name: ";
    string name;
    getline(cin, name);
    if (!name.empty() && name.back() == '\r') name.pop_back();

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);
    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "connect() failed." << endl;
        return 1;
    }

    sendLine(sock, name);
    thread(receiver, sock).detach();

    string m;
    while (getline(cin, m)) {
        if (!m.empty() && m.back() == '\r') m.pop_back();
        sendLine(sock, m);
        if (m == "/quit") break;
    }

    this_thread::sleep_for(chrono::milliseconds(200));
    closesocket(sock);
    WSACleanup();
    return 0;
}
