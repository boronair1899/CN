/*
 * Experiment 17 : DNS Lookup (URL <-> IP address)
 *
 * Compile : g++ DnsLookup.cpp -o DnsLookup -lws2_32
 * Run     : DnsLookup
 */
#include <cstring>
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == string::npos ? "" : s.substr(a, b - a + 1);
}

string cleanHost(string s) {
    size_t p = s.find("://");
    if (p != string::npos) s = s.substr(p + 3);
    p = s.find('/');
    if (p != string::npos) s = s.substr(0, p);
    return s;
}

bool isIp(const string& s, int& family) {
    unsigned char buf[16];
    if (inet_pton(AF_INET, s.c_str(), buf) == 1) { family = AF_INET; return true; }
    if (inet_pton(AF_INET6, s.c_str(), buf) == 1) { family = AF_INET6; return true; }
    return false;
}

void reverseLookup(const string& ip, int family) {
    sockaddr_storage ss{};
    socklen_t len;
    if (family == AF_INET) {
        sockaddr_in* a = (sockaddr_in*)&ss;
        a->sin_family = AF_INET;
        inet_pton(AF_INET, ip.c_str(), &a->sin_addr);
        len = sizeof(sockaddr_in);
    } else {
        sockaddr_in6* a = (sockaddr_in6*)&ss;
        a->sin6_family = AF_INET6;
        inet_pton(AF_INET6, ip.c_str(), &a->sin6_addr);
        len = sizeof(sockaddr_in6);
    }
    char host[NI_MAXHOST];
    cout << "Reverse lookup (IP -> Name)\n";
    cout << "  IP address : " << ip << "\n";
    if (getnameinfo((sockaddr*)&ss, len, host, sizeof(host), NULL, 0, NI_NAMEREQD) == 0)
        cout << "  Host name  : " << host << endl;
    else
        cout << "  Host name  : <no PTR record found for this IP>" << endl;
}

void forwardLookup(const string& host) {
    addrinfo hints{}, *res = NULL;
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_CANONNAME;
    if (getaddrinfo(host.c_str(), NULL, &hints, &res) != 0 || res == NULL) {
        cout << "  Could not resolve \"" << host << "\" (unknown host / no internet)" << endl;
        return;
    }
    cout << "Forward lookup (Name -> IP)\n";
    cout << "  Host name      : " << host << "\n";
    if (res->ai_canonname && host != res->ai_canonname)
        cout << "  Canonical name : " << res->ai_canonname << "\n";
    vector<string> seen;
    for (addrinfo* p = res; p != NULL; p = p->ai_next) {
        char buf[INET6_ADDRSTRLEN];
        void* addr = (p->ai_family == AF_INET) ? (void*)&((sockaddr_in*)p->ai_addr)->sin_addr
                                               : (void*)&((sockaddr_in6*)p->ai_addr)->sin6_addr;
        inet_ntop(p->ai_family, addr, buf, sizeof(buf));
        bool dup = false;
        for (const string& s : seen) if (s == buf) dup = true;
        if (dup) continue;
        seen.push_back(buf);
        cout << "  " << (p->ai_family == AF_INET ? "IPv4 (A)   " : "IPv6 (AAAA)") << "    : " << buf << "\n";
    }
    cout.flush();
    freeaddrinfo(res);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    cout << "===== DNS LOOKUP (URL <-> IP) =====\n";
    while (true) {
        cout << "\nEnter a URL/host name or an IP address ('exit' to quit): ";
        string input;
        if (!getline(cin, input)) break;
        input = trim(input);
        if (input == "exit" || input == "EXIT") break;
        if (input.empty()) continue;
        int family;
        if (isIp(input, family)) reverseLookup(input, family);
        else forwardLookup(cleanHost(input));
    }

    WSACleanup();
    cout << "Bye." << endl;
    return 0;
}
