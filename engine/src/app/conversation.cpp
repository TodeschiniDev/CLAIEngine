#include "conversation.h"
#include <stdexcept>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <process.h>
#define getpid _getpid
using Socket = SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif

struct Conversation::Impl {
    Socket s = INVALID_SOCKET;
};

Conversation::Conversation(int port, bool must) : d(std::make_unique<Impl>()) {
#ifdef _WIN32
    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);
#endif
    d->s = socket(AF_INET, SOCK_STREAM, 0);
#ifndef _WIN32  // opening again right after closing. On Windows this option means another thing: two games on
    int enable = 1;  // the same port at once (a question reached the wrong game); without it the second is refused
    setsockopt(d->s, SOL_SOCKET, SO_REUSEADDR, (const char*)&enable, sizeof enable);
#endif
    sockaddr_in end{};
    end.sin_family = AF_INET;
    end.sin_port = htons((unsigned short)port);
    end.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // so esta maquina
    if (bind(d->s, (sockaddr*)&end, sizeof end) != 0 || listen(d->s, 4) != 0) {
        closesocket(d->s);
        d->s = INVALID_SOCKET;
        problem = "porta " + std::to_string(port) + " ocupada (outro jogo aberto?)";
        if (must) throw std::runtime_error(problem);
    }
}

Conversation::~Conversation() {
    if (d->s != INVALID_SOCKET) closesocket(d->s);
}

void Conversation::serve(long ms, const std::function<std::string(const std::string&)>& respond) {
    if (d->s == INVALID_SOCKET) return;
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(d->s, &fds);
    timeval t{0, ms * 1000};
    if (select(int(d->s) + 1, &fds, nullptr, nullptr, &t) <= 0) return;
    Socket c = accept(d->s, nullptr, nullptr);
    if (c == INVALID_SOCKET) return;
    std::string line;
    char ch;
    while (line.size() < 1000 && recv(c, &ch, 1, 0) == 1 && ch != '\n')
        if (ch != '\r') line += ch;
    std::string r = (line == "who" ? "pid " + std::to_string(getpid()) : respond(line)) + "\n";
    send(c, r.data(), int(r.size()), 0);
    closesocket(c);
}
