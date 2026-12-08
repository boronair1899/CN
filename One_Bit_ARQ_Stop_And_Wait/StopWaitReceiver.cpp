/*
 * Experiment 6 : One-Bit Sliding Window Protocol (Stop-and-Wait ARQ) - RECEIVER
 * UDP port 5003. Start this FIRST, then run StopWaitSender.
 *
 * Compile : g++ StopWaitReceiver.cpp -o StopWaitReceiver -lws2_32
 * Run     : StopWaitReceiver
 */
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5003;

set<int> readList(const string& prompt) {
    cout << prompt;
    string line;
    getline(cin, line);
    for (char& c : line) if (c == ',') c = ' ';
    istringstream in(line);
    set<int> st;
    int x;
    while (in >> x) st.insert(x);
    return st;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    set<int> loseFrames = readList("Frame numbers to simulate as LOST (e.g. 2 5, Enter = none): ");
    set<int> loseAcks = readList("Frame numbers whose ACK should be LOST (e.g. 3, Enter = none): ");

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (bind(sock, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "bind() failed on UDP port " << PORT << endl;
        return 1;
    }
    cout << "\nStop-and-Wait receiver listening on UDP port " << PORT << " ..." << endl;

    int expectedSeq = 0;
    char buf[1024];
    while (true) {
        sockaddr_in from{};
        int fromLen = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &fromLen);
        if (n <= 0) continue;
        buf[n] = '\0';
        string msg(buf);

        if (msg == "END") {
            cout << "\nSender finished. All frames received." << endl;
            break;
        }

        istringstream in(msg);
        string tag, data;
        int frameNo, seq;
        in >> tag >> frameNo >> seq >> data;

        if (loseFrames.erase(frameNo)) {
            cout << "[X] Frame " << frameNo << " (seq " << seq << ") LOST in channel (simulated)" << endl;
            continue;
        }

        if (seq == expectedSeq) {
            cout << "[R] Frame " << frameNo << " (seq " << seq << ") received. Data = \"" << data << "\" -> delivered" << endl;
            expectedSeq = 1 - expectedSeq;
        } else {
            cout << "[D] Frame " << frameNo << " (seq " << seq << ") is a DUPLICATE -> discarded, ACK sent again" << endl;
        }

        if (loseAcks.erase(frameNo)) {
            cout << "[X] ACK " << expectedSeq << " for frame " << frameNo << " LOST in channel (simulated)" << endl;
            continue;
        }
        string ack = "ACK " + to_string(expectedSeq);
        sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&from, sizeof(from));
        cout << "[A] Sent " << ack << endl;
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
