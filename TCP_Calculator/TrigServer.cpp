/*
 * Experiment 12 (b) : Trigonometric Calculator - TCP SERVER
 * Port 5013. Start this FIRST, then run TrigClient.
 *
 * Compile : g++ TrigServer.cpp -o TrigServer -lws2_32
 * Run     : TrigServer
 */
#include <cctype>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

const int PORT = 5013;
const double PI = 3.14159265358979323846;
const double EPS = 1e-10;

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
    v = round(v * 1e6) / 1e6;
    if (v == 0) v = 0; // avoid "-0"
    ostringstream o;
    o << v;
    return o.str();
}

string compute(const string& req) {
    istringstream in(req);
    string f, extra;
    double x;
    if (!(in >> f >> x) || (in >> extra)) return "ERROR Format must be: FUNC value";
    for (char& c : f) c = (char)toupper((unsigned char)c);

    string xs = num(x);
    double r = x * PI / 180.0;
    double s = sin(r), c = cos(r);
    if (fabs(s) < EPS) s = 0;
    if (fabs(c) < EPS) c = 0;

    if (f == "SIN")   return "RESULT " + num(s);
    if (f == "COS")   return "RESULT " + num(c);
    if (f == "TAN")   return c == 0 ? "ERROR tan(" + xs + ") is undefined"   : "RESULT " + num(s / c);
    if (f == "COSEC") return s == 0 ? "ERROR cosec(" + xs + ") is undefined" : "RESULT " + num(1 / s);
    if (f == "SEC")   return c == 0 ? "ERROR sec(" + xs + ") is undefined"   : "RESULT " + num(1 / c);
    if (f == "COT")   return s == 0 ? "ERROR cot(" + xs + ") is undefined"   : "RESULT " + num(c / s);
    if (f == "ASIN")  return fabs(x) > 1 ? "ERROR value must be between -1 and 1" : "RESULT " + num(asin(x) * 180 / PI) + " deg";
    if (f == "ACOS")  return fabs(x) > 1 ? "ERROR value must be between -1 and 1" : "RESULT " + num(acos(x) * 180 / PI) + " deg";
    if (f == "ATAN")  return "RESULT " + num(atan(x) * 180 / PI) + " deg";
    return "ERROR Unknown function " + f;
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
    cout << "Trigonometric Calculator Server on TCP port " << PORT << endl;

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
