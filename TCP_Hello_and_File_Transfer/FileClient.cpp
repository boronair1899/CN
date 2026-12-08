/*
 * Experiment 11 (b) : File Transfer - TCP CLIENT
 * Start AFTER FileServer.
 *
 * Compile : g++ FileClient.cpp -o FileClient -lws2_32
 * Run     : FileClient               (asks for server IP and file path)
 *           FileClient 192.168.1.5 sample.txt
 */
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5011;

bool sendAll(SOCKET s, const char* data, size_t n) {
    while (n > 0) {
        int k = send(s, data, (int)n, 0);
        if (k <= 0) return false;
        data += k; n -= (size_t)k;
    }
    return true;
}

bool sendLine(SOCKET s, const string& line) {
    string t = line + "\n";
    return sendAll(s, t.c_str(), t.size());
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

long long nowMs() {
    return chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count();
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

    string path;
    if (argc > 2) path = argv[2];
    else {
        cout << "Enter path of file to send (e.g. sample.txt): ";
        getline(cin, path);
    }
    string clean;
    for (char c : path) if (c != '"' && c != '\r') clean += c;
    path = clean;

    ifstream in(path, ios::binary);
    if (!in) { cout << "File not found: " << path << endl; return 1; }
    in.seekg(0, ios::end);
    long long size = (long long)in.tellg();
    in.seekg(0, ios::beg);
    size_t slash = path.find_last_of("/\\");
    string name = (slash == string::npos) ? path : path.substr(slash + 1);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "connect() failed." << endl;
        return 1;
    }
    cout << "Connected to " << ip << ":" << PORT << endl;

    sendLine(s, name);
    sendLine(s, to_string(size));
    char buf[8192];
    long long sent = 0, t0 = nowMs();
    while (in) {
        in.read(buf, sizeof(buf));
        streamsize n = in.gcount();
        if (n <= 0) break;
        if (!sendAll(s, buf, (size_t)n)) break;
        sent += n;
    }
    cout << "Sent \"" << name << "\" : " << sent << " bytes in " << nowMs() - t0 << " ms" << endl;

    string reply;
    recvLine(s, reply);
    cout << "Server reply : " << reply << endl;
    closesocket(s);
    WSACleanup();
    return 0;
}
