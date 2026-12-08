/*
 * Experiment 7 : Go-Back-N Sliding Window Protocol - RECEIVER
 * UDP port 5004. Start this FIRST.
 *
 * Compile : g++ GoBackNReceiver.cpp -o GoBackNReceiver -lws2_32
 * Run     : GoBackNReceiver
 */
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5004;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    cout << "Frame numbers to simulate as LOST (e.g. 2 5, Enter = none): ";
    string line;
    getline(cin, line);
    for (char& c : line) if (c == ',') c = ' ';
    istringstream lin(line);
    set<int> lose;
    int x;
    while (lin >> x) lose.insert(x);

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "bind() failed on UDP port " << PORT << endl;
        return 1;
    }
    cout << "\nGo-Back-N receiver listening on UDP port " << PORT << " ..." << endl;

    int expected = 0;
    char buf[1024];
    while (true) {
        sockaddr_in from{};
        int fromLen = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &fromLen);
        if (n <= 0) continue;
        buf[n] = '\0';
        string msg(buf);

        if (msg == "END") {
            cout << "\nSender finished. Frames delivered: " << expected << endl;
            break;
        }

        istringstream in(msg);
        string tag;
        int f;
        in >> tag >> f;

        if (lose.erase(f)) {
            cout << "[X] Frame " << f << " LOST in channel (simulated)" << endl;
            continue;
        }
        if (f == expected) {
            cout << "[R] Frame " << f << " received in order -> delivered" << endl;
            expected++;
        } else {
            cout << "[D] Frame " << f << " out of order (expecting " << expected << ") -> DISCARDED" << endl;
        }

        int ackNo = expected - 1;
        string ack = "ACK " + to_string(ackNo);
        sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&from, sizeof(from));
        cout << "    Sent ACK " << ackNo << (ackNo < 0 ? " (nothing received yet)" : "") << endl;
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
