/*
 * Experiment 12 (a) : Arithmetic Calculator - TCP SERVER
 * Port 5012. Start this FIRST, then run ArithmeticClient.
 *
 * Compile : g++ ArithmeticServer.cpp -o ArithmeticServer -lws2_32
 * Run     : ArithmeticServer
 */
#include <cctype>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5012;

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

string num(double v) {
    ostringstream o;
    o.precision(10);
    o << v;
    return o.str();
}

string compute(const string& req) {
    istringstream in(req);
    string op, extra;
    double a, b;
    if (!(in >> op >> a >> b) || (in >> extra)) return "ERROR Format must be: OP a b";
    for (char& c : op) c = (char)toupper((unsigned char)c);
    if (op == "ADD") return "RESULT " + num(a + b);
    if (op == "SUB") return "RESULT " + num(a - b);
    if (op == "MUL") return "RESULT " + num(a * b);
    if (op == "DIV") return b == 0 ? "ERROR Division by zero" : "RESULT " + num(a / b);
    if (op == "MOD") return b == 0 ? "ERROR Modulo by zero" : "RESULT " + num(fmod(a, b));
    if (op == "POW") return "RESULT " + num(pow(a, b));
    return "ERROR Unknown operation " + op;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);
    if (::bind(server, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cout << "bind() failed on port " << PORT << endl;
        return 1;
    }
    listen(server, 5);
    cout << "Arithmetic Calculator Server on TCP port " << PORT << endl;

    while (true) {
        cout << "\nWaiting for client ..." << endl;
        sockaddr_in cli{};
        int cliLen = sizeof(cli);
        SOCKET s = accept(server, (sockaddr*)&cli, &cliLen);
        cout << "Client connected : " << inet_ntoa(cli.sin_addr) << endl;

        string req;
        while (recvLine(s, req)) {
            if (req == "EXIT") break;
            string res = compute(req);
            cout << "Request: " << req << "   ->   " << res << endl;
            sendLine(s, res);
        }
        closesocket(s);
        cout << "Client disconnected." << endl;
    }
    closesocket(server);
    WSACleanup();
    return 0;
}
