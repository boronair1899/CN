/*
 * Experiment 11 (b) : File Transfer - TCP SERVER
 * Port 5011. Start this FIRST, then run FileClient.
 *
 * Compile : g++ FileServer.cpp -o FileServer -lws2_32
 * Run     : FileServer
 */
#include <algorithm>
#include <direct.h>
#include <fstream>
#include <iostream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5011;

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
    _mkdir("received_files");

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
    cout << "File Server listening on TCP port " << PORT << endl;
    cout << "Files will be saved in the folder : received_files" << endl;

    while (true) {
        cout << "\nWaiting for a client ..." << endl;
        sockaddr_in cli{};
        int cliLen = sizeof(cli);
        SOCKET s = accept(server, (sockaddr*)&cli, &cliLen);
        cout << "Client connected : " << inet_ntoa(cli.sin_addr) << endl;

        string name, sizeStr;
        if (!recvLine(s, name) || !recvLine(s, sizeStr)) { closesocket(s); continue; }
        size_t slash = name.find_last_of("/\\");
        if (slash != string::npos) name = name.substr(slash + 1);
        long long size = stoll(sizeStr);
        cout << "Receiving \"" << name << "\" (" << size << " bytes) ..." << endl;

        string path = "received_files/" + name;
        ofstream out(path, ios::binary);
        char buf[8192];
        long long done = 0;
        while (done < size) {
            int want = (int)min<long long>(sizeof(buf), size - done);
            int n = recv(s, buf, want, 0);
            if (n <= 0) break;
            out.write(buf, n);
            done += n;
        }
        out.close();
        cout << "Saved " << done << " bytes to " << path << endl;
        sendLine(s, done == size ? "File received successfully (" + to_string(done) + " bytes)"
                                 : "Transfer incomplete!");
        closesocket(s);
    }
    closesocket(server);
    WSACleanup();
    return 0;
}
