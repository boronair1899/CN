/*
 * Experiment 5 : CRC (Cyclic Redundancy Check) - RECEIVER
 * TCP port 5002. Start this FIRST, then run CRCSender.
 *
 * Compile : g++ CRCReceiver.cpp -o CRCReceiver -lws2_32
 * Run     : CRCReceiver
 */
#include <iostream>
#include <sstream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5002;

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

string mod2Remainder(string a, const string& gen) {
    for (size_t i = 0; i + gen.size() <= a.size(); i++)
        if (a[i] == '1')
            for (size_t j = 0; j < gen.size(); j++) a[i + j] = (a[i + j] == gen[j]) ? '0' : '1';
    return a.substr(a.size() - (gen.size() - 1));
}

bool allZero(const string& s) { return s.find('1') == string::npos; }

string bitsToText(const string& bits) {
    string t;
    for (size_t i = 0; i + 8 <= bits.size(); i += 8) t += (char)stoi(bits.substr(i, 8), nullptr, 2);
    return t;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (bind(server, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "bind() failed on port " << PORT << endl;
        return 1;
    }
    listen(server, 5);
    cout << "CRC Receiver started. Waiting for sender on port " << PORT << " ..." << endl;

    sockaddr_in cli{};
    int cliLen = sizeof(cli);
    SOCKET s = accept(server, (sockaddr*)&cli, &cliLen);
    cout << "Connected to sender : " << inet_ntoa(cli.sin_addr) << endl;

    string line;
    while (recvLine(s, line)) {
        if (line == "EXIT") break;
        istringstream in(line);
        string tag, gen, code, kind;
        in >> tag >> gen >> code >> kind;
        bool isText = (kind == "T");
        size_t r = gen.size() - 1;

        cout << "\n------------------------------------------\n";
        cout << "Generator polynomial : " << gen << "\n";
        cout << "Received codeword    : " << code << "\n";
        string rem = mod2Remainder(code, gen);
        cout << "Remainder            : " << rem << "\n";

        string reply;
        if (allZero(rem)) {
            string data = code.substr(0, code.size() - r);
            cout << "Result               : Remainder is ZERO -> NO ERROR\n";
            cout << "Data bits            : " << data << "\n";
            if (isText) cout << "Data as text         : " << bitsToText(data) << "\n";
            reply = "ACK - no error";
        } else {
            cout << "Result               : Remainder is NON-ZERO -> ERROR DETECTED\n";
            int found = 0, foundPos = -1;
            for (size_t i = 0; i < code.size(); i++) {
                string t = code;
                t[i] = (t[i] == '0') ? '1' : '0';
                if (allZero(mod2Remainder(t, gen))) { found++; foundPos = (int)i; }
            }
            if (found == 1) {
                string fixed = code;
                fixed[foundPos] = (fixed[foundPos] == '0') ? '1' : '0';
                string data = fixed.substr(0, fixed.size() - r);
                cout << "Single-bit error at position " << foundPos + 1 << " -> CORRECTED\n";
                cout << "Corrected codeword   : " << fixed << "\n";
                cout << "Data bits            : " << data << "\n";
                if (isText) cout << "Data as text         : " << bitsToText(data) << "\n";
                reply = "ACK - error at bit " + to_string(foundPos + 1) + " corrected";
            } else {
                cout << "Error cannot be located uniquely -> requesting retransmission (NAK)\n";
                reply = "NAK - error detected, please retransmit";
            }
        }
        cout.flush();
        sendLine(s, reply);
    }
    closesocket(s);
    closesocket(server);
    WSACleanup();
    cout << "Receiver closed." << endl;
    return 0;
}
