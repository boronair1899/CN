/*
 * Experiment 8 : Selective Repeat Sliding Window Protocol - SENDER
 * Start AFTER SelectiveRepeatReceiver.
 *
 * Compile : g++ SelectiveRepeatSender.cpp -o SelectiveRepeatSender -lws2_32
 * Run     : SelectiveRepeatSender               (asks for receiver IP)
 *           SelectiveRepeatSender 192.168.1.5
 */
#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5005;
const int TIMEOUT_MS = 2000;

long long nowMs() {
    return chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count();
}

int main(int argc, char** argv) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string ip = (argc > 1) ? argv[1] : "";
    if (ip.empty()) {
        cout << "Enter receiver IP (press Enter for 127.0.0.1): ";
        getline(cin, ip);
        if (ip.empty()) ip = "127.0.0.1";
    }

    int total, N;
    cout << "Enter total number of frames: ";
    cin >> total;
    cout << "Enter window size N (e.g. 4): ";
    cin >> N;

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    DWORD tv = 100;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));

    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &to.sin_addr);

    vector<bool> acked(total, false);
    vector<long long> sentAt(total, 0);

    string startMsg = "START " + to_string(N);
    sendto(sock, startMsg.c_str(), (int)startMsg.size(), 0, (sockaddr*)&to, sizeof(to));
    this_thread::sleep_for(chrono::milliseconds(200));

    int base = 0, next = 0;
    char buf[1024];
    while (base < total) {
        while (next < base + N && next < total) {
            string pkt = "FRAME " + to_string(next) + " Data-" + to_string(next);
            sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&to, sizeof(to));
            sentAt[next] = nowMs();
            cout << "[S] Sent frame " << next << "  (timer " << next << " started)" << endl;
            next++;
            this_thread::sleep_for(chrono::milliseconds(300));
        }

        sockaddr_in from{};
        int fromLen = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &fromLen);
        if (n > 0) {
            buf[n] = '\0';
            int ack = stoi(string(buf).substr(4));
            if (ack >= 0 && ack < total && !acked[ack]) {
                acked[ack] = true;
                cout << "[A] Received ACK " << ack << endl;
            }
            int oldBase = base;
            while (base < total && acked[base]) base++;
            if (base != oldBase && base < total)
                cout << "    Window slides -> [" << base << " .. " << min(base + N, total) - 1 << "]" << endl;
        }

        long long now = nowMs();
        for (int i = base; i < next; i++) {
            if (!acked[i] && now - sentAt[i] > TIMEOUT_MS) {
                cout << "[T] TIMEOUT for frame " << i << " -> resending ONLY frame " << i << endl;
                string pkt = "FRAME " + to_string(i) + " Data-" + to_string(i);
                sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&to, sizeof(to));
                sentAt[i] = nowMs();
            }
        }
    }

    string endMsg = "END";
    sendto(sock, endMsg.c_str(), (int)endMsg.size(), 0, (sockaddr*)&to, sizeof(to));
    cout << "\nAll " << total << " frames sent and acknowledged." << endl;
    closesocket(sock);
    WSACleanup();
    return 0;
}
