#include "conversa.h"
#include <stdexcept>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using Soquete = SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
using Soquete = int;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif

struct Conversa::Dados {
    Soquete s = INVALID_SOCKET;
};

Conversa::Conversa(int porta) : d(std::make_unique<Dados>()) {
#ifdef _WIN32
    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);
#endif
    d->s = socket(AF_INET, SOCK_STREAM, 0);
    int sim = 1;
    setsockopt(d->s, SOL_SOCKET, SO_REUSEADDR, (const char*)&sim, sizeof sim);
    sockaddr_in end{};
    end.sin_family = AF_INET;
    end.sin_port = htons((unsigned short)porta);
    end.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // so esta maquina
    if (bind(d->s, (sockaddr*)&end, sizeof end) != 0 || listen(d->s, 4) != 0)
        throw std::runtime_error("porta " + std::to_string(porta) + " ocupada (outro jogo aberto?)");
}

Conversa::~Conversa() {
    if (d->s != INVALID_SOCKET) closesocket(d->s);
}

void Conversa::atender(long ms, const std::function<std::string(const std::string&)>& responder) {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(d->s, &fds);
    timeval t{0, ms * 1000};
    if (select(int(d->s) + 1, &fds, nullptr, nullptr, &t) <= 0) return;
    Soquete c = accept(d->s, nullptr, nullptr);
    if (c == INVALID_SOCKET) return;
    std::string linha;
    char ch;
    while (linha.size() < 1000 && recv(c, &ch, 1, 0) == 1 && ch != '\n')
        if (ch != '\r') linha += ch;
    std::string r = responder(linha) + "\n";
    send(c, r.data(), int(r.size()), 0);
    closesocket(c);
}
