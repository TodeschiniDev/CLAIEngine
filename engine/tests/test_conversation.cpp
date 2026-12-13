// Conversation port: never two games on the same one (Claude's commands reached the owner's open game).
#include "conversation.h"
#include "support.h"
#include <memory>

static constexpr int PORT = 47771;  // not the games' (7777, 7788): one may be open

void tests_conversation() {
    test("conversation port: one game only", [] {
        auto first = std::make_unique<Conversation>(PORT);
        check(contains(error_of([] { Conversation second(PORT); }), "ocupada"), "a segunda devia ser recusada");
        Conversation quiet(PORT, false);  // the owner's second game: opens, without conversation
        check(contains(quiet.problem, "ocupada"), "devia dizer que esta sem conversa");
        quiet.serve(0, [](const std::string&) { return std::string("nunca"); });
        first.reset();
        Conversation again(PORT);  // closed: free at once
        check(again.problem.empty(), "devia abrir de novo");
    });
}
