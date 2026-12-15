#pragma once
#include <functional>
#include <memory>
#include <string>

// Conversation with Claude over localhost TCP: one line in, one line out,
// uma pergunta por conexao (tools/game_test.py ask). "who" responde aqui mesmo: o processo deste jogo.
class Conversation {
public:
    // Port taken by another game: an error when 'must'; otherwise this game goes on without conversation ('problem').
    explicit Conversation(int port, bool must = true);
    std::string problem;
    ~Conversation();
    // Waits up to 'ms' for a question; if one comes, answers it with the handler.
    void serve(long ms, const std::function<std::string(const std::string&)>& respond);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
