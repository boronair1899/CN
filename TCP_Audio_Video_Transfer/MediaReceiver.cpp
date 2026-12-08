/*
 * Experiment 13 : Audio / Video File Transfer using TCP - RECEIVER
 * Port 5014. Start this FIRST, then run MediaSender.
 *
 * Compile : g++ MediaReceiver.cpp -o MediaReceiver -lws2_32
 * Run     : MediaReceiver
 */
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <direct.h>
#include <fstream>
#include <iostream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5014;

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

long long nowMs() {
    return chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count();
}

unsigned int crcTable[256];
void crcInit() {
    for (unsigned int i = 0; i < 256; i++) {
        unsigned int c = i;
        for (int k = 0; k < 8; k++) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : (c >> 1);
        crcTable[i] = c;
    }
}
unsigned int crcUpdate(unsigned int crc, const char* buf, size_t n) {
    for (size_t i = 0; i < n; i++) crc = crcTable[(crc ^ (unsigned char)buf[i]) & 0xFF] ^ (crc >> 8);
    return crc;
}
string hex32(unsigned int v) { char b[16]; snprintf(b, sizeof(b), "%08x", v); return b; }

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    crcInit();
    _mkdir("received_media");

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
    cout << "Media Receiver listening on TCP port " << PORT << endl;
    cout << "Saving to folder : received_media" << endl;

    while (true) {
        cout << "\nWaiting for sender ..." << endl;
        sockaddr_in cli{};
        int cliLen = sizeof(cli);
        SOCKET s = accept(server, (sockaddr*)&cli, &cliLen);
        cout << "Sender connected : " << inet_ntoa(cli.sin_addr) << endl;

        string type, name, sizeStr;
        if (!recvLine(s, type) || !recvLine(s, name) || !recvLine(s, sizeStr)) { closesocket(s); continue; }
        size_t slash = name.find_last_of("/\\");
        if (slash != string::npos) name = name.substr(slash + 1);
        long long size = stoll(sizeStr);
        printf("Incoming %s file : %s  (%lld bytes = %.2f MB)\n", type.c_str(), name.c_str(), size, size / 1048576.0);

        string path = "received_media/" + name;
        ofstream out(path, ios::binary);
        static char buf[65536];
        unsigned int crc = 0xFFFFFFFFu;
        long long done = 0, t0 = nowMs();
        int lastPct = -1;
        while (done < size) {
            int want = (int)min<long long>(sizeof(buf), size - done);
            int n = recv(s, buf, want, 0);
            if (n <= 0) break;
            out.write(buf, n);
            crc = crcUpdate(crc, buf, (size_t)n);
            done += n;
            int pct = (int)(done * 100 / (size > 0 ? size : 1));
            if (pct / 10 != lastPct / 10) { cout << "  received " << pct << "%" << endl; lastPct = pct; }
        }
        out.close();
        long long ms = max(1LL, nowMs() - t0);
        string senderCrc;
        recvLine(s, senderCrc);
        string myCrc = hex32(crc ^ 0xFFFFFFFFu);
        printf("Received %lld bytes in %lld ms  (%.2f MB/s)\n", done, ms, (done / 1048576.0) / (ms / 1000.0));
        cout << "Sender CRC-32   : " << senderCrc << "\n";
        cout << "Receiver CRC-32 : " << myCrc << "\n";
        bool ok = (senderCrc == myCrc) && done == size;
        cout << (ok ? "Checksum MATCHED -> file received correctly. Open it from received_media."
                    : "Checksum MISMATCH -> file corrupted!") << endl;
        sendLine(s, ok ? "OK " + type + " file received, CRC-32 verified" : "FAILED checksum mismatch");
        closesocket(s);
    }
    closesocket(server);
    WSACleanup();
    return 0;
}
