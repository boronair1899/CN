/*
 * Experiment 7 : Go-Back-N Sliding Window Protocol - SENDER
 * Start AFTER GoBackNReceiver.
 *
 * Compile : g++ GoBackNSender.cpp -o GoBackNSender -lws2_32
 * Run     : GoBackNSender               (asks for receiver IP)
 *           GoBackNSender 192.168.1.5
 */
#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5004;
const int TIMEOUT_MS = 2000;

long long nowMs() {
    return chrono::duration_cast<chrono::milliseconds>(chrono::steady_clock::now().time_since_epoch()).count();
}

void sendFrame(SOCKET sock, const sockaddr_in& to, int f, bool resend) {
    string msg = "FRAME " + to_string(f) + " Data-" + to_string(f);
    sendto(sock, msg.c_str(), (int)msg.size(), 0, (sockaddr*)&to, sizeof(to));
    cout << (resend ? "[S] RE-sent frame " : "[S] Sent frame ") << f << endl;
    this_thread::sleep_for(chrono::milliseconds(300));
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
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &to.sin_addr);

    int base = 0, next = 0;
    long long timerStart = nowMs();
    char buf[1024];

    while (base < total) {
        while (next < base + N && next < total) {
            if (base == next) timerStart = nowMs();
            sendFrame(sock, to, next, false);
            next++;
        }
        cout << "    Window = [" << base << " .. " << min(base + N, total) - 1 << "]" << endl;

        long long remaining = TIMEOUT_MS - (nowMs() - timerStart);
        int n = -1;
        if (remaining > 0) {
            DWORD tv = (DWORD)remaining;
            setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
            sockaddr_in from{};
            int fromLen = sizeof(from);
            n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &fromLen);
        }

        if (n > 0) {
            buf[n] = '\0';
            int ack = stoi(string(buf).substr(4));
            if (ack >= base) {
                cout << "[A] Received ACK " << ack << " (cumulative) -> window slides" << endl;
                base = ack + 1;
                timerStart = nowMs();
            } else {
                cout << "[A] Received duplicate ACK " << ack << " - ignored" << endl;
            }
        } else {
            cout << "[T] TIMEOUT for frame " << base << " -> GO BACK and resend frames "
                 << base << " to " << next - 1 << endl;
            timerStart = nowMs();
            for (int i = base; i < next; i++) sendFrame(sock, to, i, true);
        }
    }

    string endMsg = "END";
    sendto(sock, endMsg.c_str(), (int)endMsg.size(), 0, (sockaddr*)&to, sizeof(to));
    cout << "\nAll " << total << " frames sent and acknowledged." << endl;
    closesocket(sock);
    WSACleanup();
    return 0;
}
