/*
 * Experiment 8 : Selective Repeat Sliding Window Protocol - RECEIVER
 * UDP port 5005. Start this FIRST.
 *
 * Compile : g++ SelectiveRepeatReceiver.cpp -o SelectiveRepeatReceiver -lws2_32
 * Run     : SelectiveRepeatReceiver
 */
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5005;

void sendAck(SOCKET sock, const sockaddr_in& to, int f) {
    string ack = "ACK " + to_string(f);
    sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&to, sizeof(to));
    cout << "    Sent ACK " << f << endl;
}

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
    cout << "\nSelective Repeat receiver listening on UDP port " << PORT << " ..." << endl;

    int N = 4, rb = 0;
    map<int, string> buffer;
    char buf[1024];

    while (true) {
        sockaddr_in from{};
        int fromLen = sizeof(from);
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &fromLen);
        if (n <= 0) continue;
        buf[n] = '\0';
        string msg(buf);

        if (msg == "END") {
            cout << "\nSender finished. Frames delivered: " << rb << endl;
            break;
        }

        istringstream in(msg);
        string tag, data;
        in >> tag;
        if (tag == "START") {
            in >> N;
            cout << "Sender window size = " << N << " (receiver window also " << N << ")" << endl;
            continue;
        }
        int f;
        in >> f >> data;

        if (lose.erase(f)) {
            cout << "[X] Frame " << f << " LOST in channel (simulated)" << endl;
            continue;
        }
        if (f >= rb && f < rb + N) {
            if (!buffer.count(f)) {
                buffer[f] = data;
                cout << "[R] Frame " << f << " received" << (f == rb ? "" : " OUT OF ORDER -> buffered") << endl;
            }
            sendAck(sock, from, f);
            while (buffer.count(rb)) {
                buffer.erase(rb);
                cout << "    Delivered frame " << rb << " to upper layer" << endl;
                rb++;
            }
            cout << "    Receiver window = [" << rb << " .. " << rb + N - 1 << "]  buffered=[";
            bool first = true;
            for (auto& kv : buffer) { cout << (first ? "" : ", ") << kv.first; first = false; }
            cout << "]" << endl;
        } else if (f < rb) {
            cout << "[D] Frame " << f << " is a duplicate -> ACK again" << endl;
            sendAck(sock, from, f);
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
