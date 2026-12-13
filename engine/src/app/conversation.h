#pragma once
#include <functional>
#include <memory>
#include <string>

// Conversa com o Claude por TCP so nesta maquina: uma linha de pergunta, uma de resposta,
// uma pergunta por conexao (tools/game_test.py ask). "who" responde aqui mesmo: o processo deste jogo.
class Conversation {
public:
    // Port taken by another game: an error when 'must'; otherwise this game goes on without conversation ('problem').
    explicit Conversation(int port, bool must = true);
    std::string problem;
    ~Conversation();
    // Espera ate 'ms' por uma pergunta; se vier, responde com 'responder'.
    void serve(long ms, const std::function<std::string(const std::string&)>& respond);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
