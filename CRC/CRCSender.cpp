/*
 * Experiment 5 : CRC (Cyclic Redundancy Check) - SENDER
 * Start AFTER CRCReceiver.
 *
 * Compile : g++ CRCSender.cpp -o CRCSender -lws2_32
 * Run     : CRCSender               (asks for receiver IP)
 *           CRCSender 192.168.1.5
 */
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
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

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}

string mod2Remainder(string a, const string& gen, bool showSteps) {
    if (showSteps) cout << "\nModulo-2 division steps:\n  " << a << "\n";
    for (size_t i = 0; i + gen.size() <= a.size(); i++) {
        if (a[i] == '1') {
            for (size_t j = 0; j < gen.size(); j++) a[i + j] = (a[i + j] == gen[j]) ? '0' : '1';
            if (showSteps) {
                cout << "  " << string(i, ' ') << gen << "   (XOR)\n";
                cout << "  " << a << "\n";
            }
        }
    }
    return a.substr(a.size() - (gen.size() - 1));
}

int main(int argc, char** argv) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string ip = (argc > 1) ? argv[1] : "";
    if (ip.empty()) {
        cout << "Enter receiver IP (press Enter for 127.0.0.1): ";
        getline(cin, ip);
        ip = trim(ip);
        if (ip.empty()) ip = "127.0.0.1";
    }

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "connect() to " << ip << ":" << PORT << " failed." << endl;
        return 1;
    }
    cout << "Connected to receiver " << ip << ":" << PORT << endl;

    while (true) {
        cout << "\nEnter data (binary like 1101011011 OR any text) or 'exit': ";
        string input;
        if (!getline(cin, input)) break;
        input = trim(input);
        if (input == "exit" || input == "EXIT") break;
        if (input.empty()) continue;

        string data;
        bool isText;
        if (input.find_first_not_of("01") == string::npos) {
            data = input;
            isText = false;
        } else {
            isText = true;
            for (unsigned char c : input)
                for (int i = 7; i >= 0; i--) data += ((c >> i) & 1) ? '1' : '0';
            cout << "Text converted to 8-bit ASCII: " << data << "\n";
        }

        cout << "Enter generator polynomial in binary (Enter for 1011 = x^3+x+1): ";
        string gen;
        getline(cin, gen);
        gen = trim(gen);
        if (gen.empty()) gen = "1011";
        if (gen.size() < 2 || gen.find_first_not_of("01") != string::npos || gen.front() != '1' || gen.back() != '1') {
            cout << "Generator must be binary, start and end with 1.\n";
            continue;
        }

        size_t r = gen.size() - 1;
        string padded = data + string(r, '0');
        cout << "Data                 : " << data << "\n";
        cout << "Generator            : " << gen << "   (degree r = " << r << ")\n";
        cout << "Data + " << r << " zeros       : " << padded << "\n";

        string rem = mod2Remainder(padded, gen, data.size() <= 24);
        string code = data + rem;
        cout << "\nCRC (remainder)      : " << rem << "\n";
        cout << "Transmitted codeword : " << code << "\n";

        cout << "Enter bit position (1-" << code.size() << ") to corrupt, 0 for no error: ";
        string t;
        getline(cin, t);
        int pos = 0;
        try { pos = stoi(t); } catch (...) { pos = 0; }
        if (pos >= 1 && pos <= (int)code.size()) {
            code[pos - 1] = (code[pos - 1] == '0') ? '1' : '0';
            cout << "Bit " << pos << " flipped. Sending : " << code << "\n";
        }
        sendLine(s, "CRC " + gen + " " + code + " " + (isText ? "T" : "B"));
        string reply;
        recvLine(s, reply);
        cout << "Receiver replied -> " << reply << endl;
    }
    sendLine(s, "EXIT");
    closesocket(s);
    WSACleanup();
    cout << "Sender closed." << endl;
    return 0;
}
