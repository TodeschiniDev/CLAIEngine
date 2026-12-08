#pragma once
#include <functional>
#include <memory>
#include <string>

// Conversa com o Claude por TCP so nesta maquina: uma linha de pergunta, uma de resposta,
// uma pergunta por conexao (ferramentas/perguntar.py).
class Conversation {
public:
    explicit Conversation(int port);  // lanca erro se a porta estiver ocupada
    ~Conversation();
    // Espera ate 'ms' por uma pergunta; se vier, responde com 'responder'.
    void serve(long ms, const std::function<std::string(const std::string&)>& respond);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
