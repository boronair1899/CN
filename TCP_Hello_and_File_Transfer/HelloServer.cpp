/*
 * Experiment 11 (a) : Say Hello to each other - TCP SERVER
 * Port 5010. Start this FIRST, then run HelloClient.
 *
 * Compile : g++ HelloServer.cpp -o HelloServer -lws2_32
 * Run     : HelloServer
 */
#include <iostream>
#include <string>
#include <winsock2.h>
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

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (::bind(server, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "bind() failed\n";
        return 1;
    }

    listen(server, 5);
    cout << "Hello Server is listening on TCP port " << PORT << " ..." << endl;

    sockaddr_in cli{};
    int len = sizeof(cli);
    SOCKET client = accept(server, (sockaddr*)&cli, &len);
    cout << "Client connected from " << inet_ntoa(cli.sin_addr) << ":" << ntohs(cli.sin_port) << endl;

    string msg;
    recvLine(client, msg);
    cout << "Client says : " << msg << endl;

    char host[256] = "server";
    gethostname(host, sizeof(host));
    string reply = string("Hello Client! This is server ") + host;
    sendLine(client, reply);
    cout << "Sent        : " << reply << endl;

    cout << "\n(You can keep chatting. Type 'bye' to end.)" << endl;
    while (recvLine(client, msg)) {
        cout << "Client : " << msg << endl;
        if (msg == "bye" || msg == "BYE") break;
        cout << "Server : ";
        string r;
        if (!getline(cin, r)) break;
        sendLine(client, r);
        if (r == "bye" || r == "BYE") break;
    }

    closesocket(client);
    closesocket(server);
    WSACleanup();
    cout << "Connection closed." << endl;
    return 0;
}
