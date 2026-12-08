/*
 * Experiment 6 : One-Bit Sliding Window Protocol (Stop-and-Wait ARQ) - SENDER
 * Start AFTER StopWaitReceiver.
 *
 * Compile : g++ StopWaitSender.cpp -o StopWaitSender -lws2_32
 * Run     : StopWaitSender               (asks for receiver IP)
 *           StopWaitSender 192.168.1.5
 */
#include <chrono>
#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5003;
const int TIMEOUT_MS = 2000;

int main(int argc, char** argv) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string ip = (argc > 1) ? argv[1] : "";
    if (ip.empty()) {
        cout << "Enter receiver IP (press Enter for 127.0.0.1): ";
        getline(cin, ip);
        if (ip.empty()) ip = "127.0.0.1";
    }

    cout << "Enter number of frames to send: ";
    int total = 0;
    cin >> total;

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    DWORD tv = TIMEOUT_MS;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));

    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &to.sin_addr);

    int seq = 0;
    char buf[1024];
    for (int frame = 0; frame < total; frame++) {
        string pkt = "FRAME " + to_string(frame) + " " + to_string(seq) + " Frame-Data-" + to_string(frame);
        bool acked = false;
        int attempt = 0;
        while (!acked) {
            attempt++;
            sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&to, sizeof(to));
            cout << (attempt == 1 ? "[S] Sent " : "[S] RE-sent ") << "frame " << frame
                 << " (seq " << seq << ") -> timer started" << endl;

            sockaddr_in from{};
            int fromLen = sizeof(from);
            int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &fromLen);
            if (n > 0) {
                buf[n] = '\0';
                string ack(buf);
                int ackNo = stoi(ack.substr(4));
                if (ackNo == 1 - seq) {
                    cout << "[A] Received " << ack << " -> frame " << frame << " acknowledged\n" << endl;
                    acked = true;
                } else {
                    cout << "[A] Received " << ack << " (unexpected) - ignored" << endl;
                }
            } else {
                cout << "[T] TIMEOUT for frame " << frame << " - no ACK in " << TIMEOUT_MS << " ms" << endl;
            }
        }
        seq = 1 - seq;
        this_thread::sleep_for(chrono::milliseconds(500));
    }

    string endMsg = "END";
    sendto(sock, endMsg.c_str(), (int)endMsg.size(), 0, (sockaddr*)&to, sizeof(to));
    cout << "All " << total << " frames sent successfully." << endl;
    closesocket(sock);
    WSACleanup();
    return 0;
}
