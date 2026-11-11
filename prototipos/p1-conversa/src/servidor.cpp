// Jogo rodando em tempo real (60 passos/s) que responde perguntas por TCP em 127.0.0.1.
// Uma pergunta por conexao: o cliente manda uma linha e recebe uma linha.
#include "comandos.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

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

namespace {

Soquete escutar(int porta) {
    Soquete s = socket(AF_INET, SOCK_STREAM, 0);
    int sim = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&sim, sizeof sim);
    sockaddr_in end{};
    end.sin_family = AF_INET;
    end.sin_port = htons((unsigned short)porta);
    end.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // so esta maquina
    if (bind(s, (sockaddr*)&end, sizeof end) != 0 || listen(s, 4) != 0) return INVALID_SOCKET;
    return s;
}

// Espera ate 'ms' por uma conexao; se vier, responde uma linha.
void atender(Soquete servidor, Jogo& j, long ms) {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(servidor, &fds);
    timeval t{0, ms * 1000};
    if (select(int(servidor) + 1, &fds, nullptr, nullptr, &t) <= 0) return;
    Soquete c = accept(servidor, nullptr, nullptr);
    if (c == INVALID_SOCKET) return;
    std::string linha;
    char ch;
    while (linha.size() < 1000 && recv(c, &ch, 1, 0) == 1 && ch != '\n')
        if (ch != '\r') linha += ch;
    std::string r = responder(j, linha) + "\n";
    send(c, r.data(), int(r.size()), 0);
    closesocket(c);
}

}  // namespace

int main(int argc, char** argv) {
    int porta = argc > 1 ? std::atoi(argv[1]) : 7777;
#ifdef _WIN32
    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);
#endif
    Jogo j;
    try {
        carregar(j, CLAI_PASTA_JOGO);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro ao carregar: %s\n", e.what());
        return 1;
    }
    Soquete s = escutar(porta);
    if (s == INVALID_SOCKET) {
        std::fprintf(stderr, "porta %d ocupada\n", porta);
        return 1;
    }
    std::printf("jogo rodando, porta %d\n", porta);
    std::fflush(stdout);

    using Relogio = std::chrono::steady_clock;  // relogio so aqui, fora da simulacao
    const auto intervalo = std::chrono::microseconds(16667);
    auto proximo = Relogio::now() + intervalo;
    while (!j.encerrar) {
        auto falta = std::chrono::duration_cast<std::chrono::milliseconds>(proximo - Relogio::now()).count();
        atender(s, j, falta > 0 ? long(falta) : 0);
        if (Relogio::now() < proximo) continue;
        proximo += intervalo;
        if (j.pausado) continue;
        try {
            passo(j.scripts, j.estado);
        } catch (const std::exception& e) {
            j.pausado = true;
            std::fprintf(stderr, "erro no script, jogo pausado: %s\n", e.what());
        }
    }
    closesocket(s);
    return 0;
}
