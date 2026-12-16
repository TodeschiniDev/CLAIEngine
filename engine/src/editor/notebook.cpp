#include "notebook.h"
#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace {

fs::file_time_type time_of(const std::string& path) {
    std::error_code e;
    const auto t = fs::last_write_time(path, e);
    return e ? fs::file_time_type{} : t;
}

bool read(const std::string& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), {});
    std::erase(out, '\r');
    return true;
}

}  // namespace

std::vector<Step> read_steps(const std::string& text) {
    std::vector<Step> out;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) {
        const size_t from = line.find_first_not_of(" \t\r");
        if (from == std::string::npos) continue;
        line = line.substr(from, line.find_last_not_of(" \t\r") - from + 1);
        const size_t kind = line.size() > 2 && line[1] == ' ' ? std::string("#->x?").find(line[0]) : std::string::npos;
        if (kind != std::string::npos) out.push_back({Step::Kind(kind), line.substr(2), ""});
        else if (!out.empty()) out.back().detail += (out.back().detail.empty() ? "" : "\n") + line;
    }
    return out;
}

void Notebook::refresh() {
    if (folder.empty()) return;
    const std::string steps_file = folder + "/next_steps.txt", notes_file = folder + "/notes.txt";
    if (const Time t = time_of(steps_file); t != steps_time) {
        std::string text;
        if (read(steps_file, text) || t == Time{}) steps = read_steps(text), steps_time = t;
    }
    if (const Time t = time_of(notes_file); t != notes_time || unread) {
        std::string text;
        unread = t != Time{} && !read(notes_file, text);
        error = unread ? "Não consegui ler as anotações: " + notes_file : "";
        if (!unread && t != Time{}) notes = text;  // file gone: what is on the screen stays
        if (!unread) notes_time = t;
    }
}

void Notebook::save() {
    if (folder.empty() || unread) return;
    const std::string file = folder + "/notes.txt", fresh = file + ".new";
    std::error_code e;
    fs::create_directories(folder, e);
    // A whole new file takes the place of the old: a crash in the middle never leaves half of it.
    std::ofstream out(fresh, std::ios::binary);
    out << notes;
    out.close();
    if (out) fs::rename(fresh, file, e);
    error = !out || e ? "Não consegui salvar as anotações: " + file : "";
    if (error.empty()) notes_time = time_of(file);
}
