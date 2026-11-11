#pragma once
#include <functional>
#include <memory>
#include <string>

// Conversa com o Claude por TCP so nesta maquina: uma linha de pergunta, uma de resposta,
// uma pergunta por conexao (ferramentas/perguntar.py).
class Conversa {
public:
    explicit Conversa(int porta);  // lanca erro se a porta estiver ocupada
    ~Conversa();
    // Espera ate 'ms' por uma pergunta; se vier, responde com 'responder'.
    void atender(long ms, const std::function<std::string(const std::string&)>& responder);

private:
    struct Dados;
    std::unique_ptr<Dados> d;
};
