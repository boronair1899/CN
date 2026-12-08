/*
 * Experiment 20 : Multithreaded Peer-to-Peer Chat using UDP
 * Run in two terminals (same PC) or on two PCs.
 *
 * Compile : g++ UdpChatPeer.cpp -o UdpChatPeer -lws2_32
 * Run     : UdpChatPeer 6001 127.0.0.1 6002    (terminal 1)
 *           UdpChatPeer 6002 127.0.0.1 6001    (terminal 2)
 */
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

SOCKET sock;
volatile bool running = true;

void receiver() {
    char buf[4096];
    while (running) {
        sockaddr_in from{};
        int fromLen = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &fromLen);
        if (n <= 0) { if (!running) break; continue; }
        buf[n] = '\0';
        cout << "[" << inet_ntoa(from.sin_addr) << ":" << ntohs(from.sin_port) << "] " << buf << endl;
    }
}

string ask(const string& prompt) {
    cout << prompt;
    string t;
    getline(cin, t);
    if (!t.empty() && t.back() == '\r') t.pop_back();
    return t;
}

int main(int argc, char** argv) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int myPort, otherPort;
    string otherIp;
    if (argc == 4) {
        myPort = stoi(argv[1]);
        otherIp = argv[2];
        otherPort = stoi(argv[3]);
    } else {
        myPort = stoi(ask("My UDP port (e.g. 6001): "));
        otherIp = ask("Other peer IP (e.g. 127.0.0.1): ");
        otherPort = stoi(ask("Other peer UDP port (e.g. 6002): "));
    }
    string name = ask("Your name: ");

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in myAddr{};
    myAddr.sin_family = AF_INET;
    myAddr.sin_addr.s_addr = INADDR_ANY;
    myAddr.sin_port = htons((unsigned short)myPort);
    if (::bind(sock, (sockaddr*)&myAddr, sizeof(myAddr)) != 0) {
        cout << "bind() failed on UDP port " << myPort << endl;
        return 1;
    }

    sockaddr_in other{};
    other.sin_family = AF_INET;
    other.sin_port = htons((unsigned short)otherPort);
    inet_pton(AF_INET, otherIp.c_str(), &other.sin_addr);

    cout << "UDP chat started. Listening on port " << myPort << ", sending to "
         << otherIp << ":" << otherPort << ". Type /quit to exit.\n" << endl;

    thread(receiver).detach();

    string online = "*** " + name + " is online";
    sendto(sock, online.c_str(), (int)online.size(), 0, (sockaddr*)&other, sizeof(other));

    string m;
    while (getline(cin, m)) {
        if (!m.empty() && m.back() == '\r') m.pop_back();
        if (m == "/quit") {
            string bye = "*** " + name + " left the chat";
            sendto(sock, bye.c_str(), (int)bye.size(), 0, (sockaddr*)&other, sizeof(other));
            break;
        }
        string msg = name + ": " + m;
        sendto(sock, msg.c_str(), (int)msg.size(), 0, (sockaddr*)&other, sizeof(other));
    }

    running = false;
    closesocket(sock);
    WSACleanup();
    cout << "Chat closed." << endl;
    return 0;
}
