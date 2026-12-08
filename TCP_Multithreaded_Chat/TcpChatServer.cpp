/*
 * Experiment 19 : Multithreaded Chat Application using TCP - SERVER
 * Port 5020. Start this FIRST, then run multiple TcpChatClient instances.
 *
 * Compile : g++ TcpChatServer.cpp -o TcpChatServer -lws2_32
 * Run     : TcpChatServer
 */
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5020;

vector<SOCKET> clients;
mutex clientsLock;
int threadCounter = 0;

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

void broadcast(const string& msg, SOCKET except) {
    lock_guard<mutex> lk(clientsLock);
    cout << msg << endl;
    for (SOCKET c : clients) if (c != except) sendLine(c, msg);
}

void clientHandler(SOCKET s, string ip, int threadNo) {
    string name;
    if (recvLine(s, name)) {
        int online = 0;
        {
            lock_guard<mutex> lk(clientsLock);
            clients.push_back(s);
            online = (int)clients.size();
        }
        sendLine(s, "Welcome " + name + "! " + to_string(online) + " user(s) online. Type /quit to leave.");
        broadcast("*** " + name + " joined the chat (" + ip + ") [handler thread #" + to_string(threadNo) + "]", s);

        string msg;
        while (recvLine(s, msg)) {
            if (msg == "/quit") break;
            broadcast(name + ": " + msg, s);
        }
        {
            lock_guard<mutex> lk(clientsLock);
            for (size_t i = 0; i < clients.size(); i++)
                if (clients[i] == s) { clients.erase(clients.begin() + i); break; }
        }
        broadcast("*** " + name + " left the chat", INVALID_SOCKET);
    }
    closesocket(s);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (::bind(server, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "bind() failed on port " << PORT << endl;
        return 1;
    }
    listen(server, 5);
    cout << "Multithreaded TCP Chat Server running on port " << PORT << endl;

    while (true) {
        sockaddr_in cli{};
        int cliLen = sizeof(cli);
        SOCKET s = accept(server, (sockaddr*)&cli, &cliLen);
        if (s == INVALID_SOCKET) continue;
        thread(clientHandler, s, string(inet_ntoa(cli.sin_addr)), ++threadCounter).detach();
    }

    closesocket(server);
    WSACleanup();
    return 0;
}
