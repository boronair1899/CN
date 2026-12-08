/*
 * Experiment 14 : File Transfer (script, text, audio, video) using UDP - SENDER
 * Start AFTER UdpFileReceiver.
 *
 * Compile : g++ UdpFileSender.cpp -o UdpFileSender -lws2_32
 * Run     : UdpFileSender               (asks for receiver IP)
 *           UdpFileSender 192.168.1.5
 */
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5015;
const int CHUNK = 1400;
const int TIMEOUT_MS = 500;
const int MAX_RETRIES = 20;
const unsigned int ACK_START = 0xFFFFFFFFu, ACK_END = 0xFFFFFFFEu;

SOCKET sock;
sockaddr_in to{};
int retransmissions = 0;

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

void putU32(string& p, unsigned int v) { v = htonl(v); p.append((const char*)&v, 4); }

bool endsWith(const string& s, const string& e) {
    return s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0;
}

string category(string n) {
    for (char& c : n) c = (char)tolower((unsigned char)c);
    const char* script[] = {".bat", ".cmd", ".ps1", ".sh", ".py", ".js", ".java", ".c", ".cpp", ".html"};
    const char* text[]   = {".txt", ".csv", ".log", ".md", ".json", ".xml"};
    const char* audio[]  = {".mp3", ".wav", ".aac", ".m4a", ".ogg", ".flac", ".wma"};
    const char* video[]  = {".mp4", ".mkv", ".avi", ".mov", ".wmv", ".flv", ".webm", ".3gp"};
    for (const char* e : script) if (endsWith(n, e)) return "SCRIPT";
    for (const char* e : text)   if (endsWith(n, e)) return "TEXT";
    for (const char* e : audio)  if (endsWith(n, e)) return "AUDIO";
    for (const char* e : video)  if (endsWith(n, e)) return "VIDEO";
    return "OTHER";
}

bool sendReliable(const string& pkt, unsigned int expectAck) {
    char buf[64];
    for (int attempt = 0; attempt < MAX_RETRIES; attempt++) {
        if (attempt > 0) retransmissions++;
        sendto(sock, pkt.data(), (int)pkt.size(), 0, (sockaddr*)&to, sizeof(to));
        long long deadline = nowMs() + TIMEOUT_MS;
        while (true) {
            long long left = deadline - nowMs();
            if (left <= 0) break;
            DWORD tv = (DWORD)left;
            setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
            sockaddr_in from{};
            int fromLen = sizeof(from);
            int n = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&from, &fromLen);
            if (n <= 0) break;
            if (n >= 5 && buf[0] == 4) {
                unsigned int v;
                memcpy(&v, buf + 1, 4);
                if (ntohl(v) == expectAck) return true;
            }
        }
    }
    return false;
}

bool sendFile(const string& path) {
    ifstream in(path, ios::binary);
    if (!in) { cout << "File not found: " << path << endl; return false; }
    in.seekg(0, ios::end);
    long long size = (long long)in.tellg();
    in.seekg(0, ios::beg);
    size_t slash = path.find_last_of("/\\");
    string name = (slash == string::npos) ? path : path.substr(slash + 1);
    unsigned int chunks = (unsigned int)((size + CHUNK - 1) / CHUNK);

    cout << "Sending [" << category(name) << "] \"" << name << "\" : " << size << " bytes, "
         << chunks << " datagrams of up to " << CHUNK << " bytes" << endl;
    retransmissions = 0;
    long long t0 = nowMs();

    string p(1, (char)1); // START
    unsigned short nl = htons((unsigned short)name.size());
    p.append((const char*)&nl, 2);
    p += name;
    putU32(p, (unsigned int)(size >> 32));
    putU32(p, (unsigned int)(size & 0xFFFFFFFF));
    putU32(p, chunks);
    if (!sendReliable(p, ACK_START)) { cout << "ERROR: no ACK from receiver. Is it running?" << endl; return false; }

    unsigned int crc = 0xFFFFFFFFu;
    char chunk[CHUNK];
    for (unsigned int seq = 0; seq < chunks; seq++) { // DATA
        in.read(chunk, CHUNK);
        unsigned int n = (unsigned int)in.gcount();
        crc = crcUpdate(crc, chunk, n);
        string d(1, (char)2);
        putU32(d, seq);
        putU32(d, n);
        d.append(chunk, n);
        if (!sendReliable(d, seq)) { cout << "ERROR: receiver stopped answering." << endl; return false; }
        if (chunks >= 10 && (seq + 1) % (chunks / 10) == 0)
            cout << "  " << ((seq + 1) * 100ULL / chunks) << "% sent" << endl;
    }

    unsigned int finalCrc = crc ^ 0xFFFFFFFFu; // END
    string e(1, (char)3);
    putU32(e, finalCrc);
    if (!sendReliable(e, ACK_END)) { cout << "ERROR: END not acknowledged." << endl; return false; }
    printf("Finished in %lld ms, retransmissions = %d, CRC-32 = %08x\n", nowMs() - t0, retransmissions, finalCrc);
    return true;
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

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    to.sin_family = AF_INET;
    to.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &to.sin_addr);

    while (true) {
        cout << "\nEnter file path to send (script/text/audio/video) or 'exit': ";
        string path;
        if (!getline(cin, path)) break;
        string clean;
        for (char c : path) if (c != '"' && c != '\r') clean += c;
        if (clean == "exit" || clean == "EXIT") break;
        if (clean.empty()) continue;
        sendFile(clean);
    }

    closesocket(sock);
    WSACleanup();
    cout << "Sender closed." << endl;
    return 0;
}
