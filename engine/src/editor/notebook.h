// The owner's two texts, in <game>/planning/: the next steps (Claude writes, he reads) and his notes (he writes,
// saved at each key). Both read again when the file changes outside.
#pragma once
#include <filesystem>
#include <string>
#include <vector>

struct Step {
    enum Kind { section, todo, now, done, question } kind = todo;
    std::string text, detail;
};

// "# section", "- to do", "> now", "x done", "? he decides"; any other line = detail of the one above.
std::vector<Step> read_steps(const std::string& text);

class Notebook {
public:
    std::string folder;  // "" = nothing to read or write
    std::vector<Step> steps;
    std::string notes, error;  // error: why the notes are not safe on disk ("" = saved)
    void refresh();            // cheap when nothing changed
    void save();               // the notes; never over a file that could not be read

private:
    using Time = std::filesystem::file_time_type;
    Time steps_time{}, notes_time{};
    bool unread = false;
};
