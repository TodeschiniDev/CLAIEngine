// The owner's texts, in <game>/planning/: the next steps (Claude writes, he reads and answers), his notes and answers
// (he writes, saved at each key), pictures he pastes (images/N.png, "[imagem N]" in the text) and the call to Claude:
// "send.txt" appears with everything he wrote; tools/listen.py, running in Claude's chat, takes it and wakes Claude.
#pragma once
#include "image.h"
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

struct Step {
    enum Kind { section, todo, now, done, question, test, group } kind = todo;
    std::string text, detail;
};

// "## group" (sections under it, until the next group: owner 18/12/2026), "# section", "- to do", "> now", "x done",
// "? he decides", "* he tests"; any other line = detail of the one above.
std::vector<Step> read_steps(const std::string& text);

// A text file edited here that may change outside too.
struct KeptText {
    std::string path, text, error;  // error: why the text is not safe on disk ("" = saved)
    bool refresh();                 // true = it changed outside and was read again; cheap when nothing changed
    void save();                    // never over a file that could not be read

private:
    std::filesystem::file_time_type time{};
    bool unread = false;
};

struct Answer {  // what he says of a step (found by the step's text)
    bool worked = false;
    std::string note;
};

class Notebook {
public:
    KeptText notes;
    KeptText ideas;  // ideas.txt: his ideas not decided yet; never sent nor copied with the rest
    std::vector<Step> steps;
    std::map<std::string, Answer> answers;
    std::string reply;                 // Claude's last words to him (reply.txt)
    std::function<Image()> clipboard;  // the picture copied in the system, if any

    void open(const std::string& folder);
    void refresh();
    void save_answers();
    std::string error() const { return !notes.error.empty() ? notes.error : !ideas.error.empty() ? ideas.error : answers_file.error; }
    std::string paste_image();            // keeps the copied picture; returns what goes in the text ("" = none copied)
    std::string image_path(int n) const;
    std::string everything() const;       // notes + answers to the steps there are + where the pictures are
    bool empty() const;
    void send();
    bool sent() const;       // waiting for Claude to take it
    bool listening() const;  // Claude's chat is waiting for a call right now

private:
    std::string folder;
    KeptText steps_file, answers_file, reply_file;
};

std::vector<int> images_in(const std::string& text);  // the numbers of "[imagem N]", in order, once each
std::string write_answers(const std::map<std::string, Answer>& answers);
std::map<std::string, Answer> read_answers(const std::string& text);
