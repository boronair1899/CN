/*
 * Experiment 13 : Audio / Video File Transfer using TCP - SENDER
 * Start AFTER MediaReceiver.
 *
 * Compile : g++ MediaSender.cpp -o MediaSender -lws2_32
 * Run     : MediaSender               (asks for receiver IP and file)
 *           MediaSender 192.168.1.5 song.mp3
 */
#include <cctype>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5014;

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

bool endsWith(const string& s, const string& e) {
    return s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0;
}

string typeOf(string n) {
    for (char& c : n) c = (char)tolower((unsigned char)c);
    const char* audio[] = {".mp3", ".wav", ".aac", ".m4a", ".ogg", ".flac", ".wma"};
    const char* video[] = {".mp4", ".mkv", ".avi", ".mov", ".wmv", ".flv", ".webm", ".3gp"};
    for (const char* e : audio) if (endsWith(n, e)) return "AUDIO";
    for (const char* e : video) if (endsWith(n, e)) return "VIDEO";
    return "OTHER";
}

int main(int argc, char** argv) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    crcInit();

    string ip = (argc > 1) ? argv[1] : "";
    if (ip.empty()) {
        cout << "Enter receiver IP (press Enter for 127.0.0.1): ";
        getline(cin, ip);
        if (ip.empty()) ip = "127.0.0.1";
    }

    string path;
    if (argc > 2) path = argv[2];
    else {
        cout << "Enter path of AUDIO or VIDEO file (e.g. song.mp3 / clip.mp4): ";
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
    string type = typeOf(name);
    if (type == "OTHER") cout << "Warning: not a known audio/video extension, sending anyway." << endl;
    cout << "File type detected : " << type << endl;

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

    sendLine(s, type);
    sendLine(s, name);
    sendLine(s, to_string(size));

    static char buf[65536];
    unsigned int crc = 0xFFFFFFFFu;
    long long sent = 0, t0 = nowMs();
    int lastPct = -1;
    while (in) {
        in.read(buf, sizeof(buf));
        streamsize n = in.gcount();
        if (n <= 0) break;
        if (!sendAll(s, buf, (size_t)n)) { cout << "Connection lost!" << endl; return 1; }
        crc = crcUpdate(crc, buf, (size_t)n);
        sent += n;
        int pct = (int)(sent * 100 / (size > 0 ? size : 1));
        if (pct / 10 != lastPct / 10) { cout << "  sent " << pct << "%" << endl; lastPct = pct; }
    }
    string crcHex = hex32(crc ^ 0xFFFFFFFFu);
    sendLine(s, crcHex);
    cout << "Sent " << sent << " bytes in " << nowMs() - t0 << " ms. CRC-32 = " << crcHex << endl;

    string reply;
    recvLine(s, reply);
    cout << "Receiver reply : " << reply << endl;
    closesocket(s);
    WSACleanup();
    return 0;
}
