/*
 * Experiment 14 : File Transfer (script, text, audio, video) using UDP - RECEIVER
 * UDP port 5015. Start this FIRST, then run UdpFileSender.
 *
 * Compile : g++ UdpFileReceiver.cpp -o UdpFileReceiver -lws2_32
 * Run     : UdpFileReceiver
 */
#include <chrono>
#include <cstdio>
#include <cstring>
#include <direct.h>
#include <fstream>
#include <iostream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5015;
const unsigned int ACK_START = 0xFFFFFFFFu, ACK_END = 0xFFFFFFFEu;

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

unsigned int getU32(const string& p, size_t off) {
    unsigned int v;
    memcpy(&v, p.data() + off, 4);
    return ntohl(v);
}

void sendAck(SOCKET sock, const sockaddr_in& to, unsigned int seq) {
    string a(5, '\0');
    a[0] = 4;
    unsigned int n = htonl(seq);
    memcpy(&a[1], &n, 4);
    sendto(sock, a.data(), (int)a.size(), 0, (sockaddr*)&to, sizeof(to));
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    crcInit();
    _mkdir("udp_received");

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (::bind(sock, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "bind() failed on UDP port " << PORT << endl;
        return 1;
    }
    cout << "UDP File Receiver listening on UDP port " << PORT << endl;
    cout << "Saving to folder : udp_received" << endl;

    bool active = false;
    string name;
    long long size = 0, received = 0, t0 = 0;
    unsigned int chunks = 0, expected = 0, crc = 0;
    ofstream out;
    char buf[65536];

    while (true) {
        sockaddr_in from{};
        int fromLen = sizeof(from);
        int lenRecv = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&from, &fromLen);
        if (lenRecv <= 0) continue;
        string p(buf, lenRecv);
        int type = p[0];

        if (type == 1 && p.size() >= 3) { // START
            unsigned short nl;
            memcpy(&nl, p.data() + 1, 2);
            nl = ntohs(nl);
            string n = p.substr(3, nl);
            size_t slash = n.find_last_of("/\\");
            if (slash != string::npos) n = n.substr(slash + 1);
            long long sz = ((long long)getU32(p, 3 + nl) << 32) | getU32(p, 7 + nl);
            unsigned int ch = getU32(p, 11 + nl);
            if (!active) {
                name = n; size = sz; chunks = ch; expected = 0; received = 0;
                out.open("udp_received/" + name, ios::binary | ios::trunc);
                crc = 0xFFFFFFFFu;
                active = true;
                t0 = nowMs();
                cout << "\nReceiving \"" << name << "\" from " << inet_ntoa(from.sin_addr) << " : "
                     << size << " bytes in " << chunks << " datagrams" << endl;
            }
            sendAck(sock, from, ACK_START);
        } else if (type == 2 && active && p.size() >= 9) { // DATA
            unsigned int seq = getU32(p, 1);
            unsigned int len = getU32(p, 5);
            if (seq == expected && p.size() >= 9 + len) {
                out.write(p.data() + 9, len);
                crc = crcUpdate(crc, p.data() + 9, len);
                received += len;
                expected++;
                if (chunks >= 10 && expected % (chunks / 10) == 0)
                    cout << "  " << (expected * 100ULL / chunks) << "% (" << expected << "/" << chunks << " datagrams)" << endl;
            }
            sendAck(sock, from, seq);
        } else if (type == 3 && p.size() >= 5) { // END
            if (active) {
                unsigned int senderCrc = getU32(p, 1);
                out.close();
                active = false;
                unsigned int myCrc = crc ^ 0xFFFFFFFFu;
                printf("Done: %lld bytes in %lld ms\n", received, nowMs() - t0);
                printf("Sender CRC-32   : %08x\n", senderCrc);
                printf("Receiver CRC-32 : %08x\n", myCrc);
                cout << (senderCrc == myCrc ? "File \"" + name + "\" received CORRECTLY."
                                            : "File \"" + name + "\" CORRUPTED!") << endl;
            }
            sendAck(sock, from, ACK_END);
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
