#include "notebook.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

namespace {

const std::string TAG = "[imagem ";

// A whole new file takes the place of the old: a crash in the middle never leaves half of it.
bool write_whole(const std::string& path, const std::string& text) {
    std::error_code e;
    fs::create_directories(fs::path(path).parent_path(), e);
    std::ofstream out(path + ".new", std::ios::binary);
    out << text;
    out.close();
    if (out) fs::rename(path + ".new", path, e);
    return out && !e;
}

std::vector<std::string> lines_of(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    for (std::string line; std::getline(in, line);) out.push_back(line);
    return out;
}

}  // namespace

std::vector<Step> read_steps(const std::string& text) {
    std::vector<Step> out;
    for (std::string line : lines_of(text)) {
        const size_t from = line.find_first_not_of(" \t\r");
        if (from == std::string::npos) continue;
        line = line.substr(from, line.find_last_not_of(" \t\r") - from + 1);
        const size_t kind = line.size() > 2 && line[1] == ' ' ? std::string("#->x?*").find(line[0]) : std::string::npos;
        if (line.rfind("## ", 0) == 0) out.push_back({Step::group, line.substr(3), ""});
        else if (kind != std::string::npos) out.push_back({Step::Kind(kind), line.substr(2), ""});
        else if (!out.empty()) out.back().detail += (out.back().detail.empty() ? "" : "\n") + line;
    }
    return out;
}

bool KeptText::refresh() {
    if (path.empty()) return false;
    std::error_code e;
    fs::file_time_type now = fs::last_write_time(path, e);
    if (e) now = {};
    if (now == time && !unread) return false;
    if (now == fs::file_time_type{}) return time = now, unread = false, false;  // file gone: what is on the screen stays
    std::ifstream in(path, std::ios::binary);
    unread = !in;
    error = unread ? "Não consegui ler " + path : "";
    if (unread) return false;
    text.assign(std::istreambuf_iterator<char>(in), {});
    std::erase(text, '\r');
    time = now;
    return true;
}

void KeptText::save() {
    if (path.empty() || unread) return;
    error = write_whole(path, text) ? "" : "Não consegui salvar " + path;
    std::error_code e;
    if (error.empty()) time = fs::last_write_time(path, e);
}

std::string write_answers(const std::map<std::string, Answer>& answers) {
    std::string out;
    for (const auto& [step, a] : answers) {
        if (!a.worked && a.note.empty()) continue;
        out += "# " + step + "\n" + (a.worked ? "ok\n" : "");
        if (!a.note.empty())
            for (const std::string& line : lines_of(a.note)) out += "| " + line + "\n";
    }
    return out;
}

std::map<std::string, Answer> read_answers(const std::string& text) {
    std::map<std::string, Answer> out;
    Answer* a = nullptr;
    for (const std::string& line : lines_of(text)) {
        if (line.rfind("# ", 0) == 0) a = &out[line.substr(2)];
        else if (a && line == "ok") a->worked = true;
        else if (a && line.rfind("| ", 0) == 0) a->note += (a->note.empty() ? "" : "\n") + line.substr(2);
    }
    return out;
}

std::vector<int> images_in(const std::string& text) {
    std::vector<int> out;
    for (size_t at = text.find(TAG); at != std::string::npos; at = text.find(TAG, at + 1)) {
        const size_t from = at + TAG.size(), end = text.find_first_not_of("0123456789", from);
        if (end == std::string::npos || text[end] != ']' || end == from || end - from > 6) continue;
        const int n = std::stoi(text.substr(from, end - from));
        if (std::find(out.begin(), out.end(), n) == out.end()) out.push_back(n);
    }
    return out;
}

void Notebook::open(const std::string& where) {
    folder = where;
    notes.path = folder + "/notes.txt", ideas.path = folder + "/ideas.txt", steps_file.path = folder + "/next_steps.txt";
    answers_file.path = folder + "/answers.txt", reply_file.path = folder + "/reply.txt";
}

void Notebook::refresh() {
    notes.refresh();
    ideas.refresh();
    if (steps_file.refresh()) steps = read_steps(steps_file.text);
    if (answers_file.refresh()) answers = read_answers(answers_file.text);
    if (reply_file.refresh()) reply = reply_file.text;
}

void Notebook::save_answers() { answers_file.text = write_answers(answers), answers_file.save(); }

std::string Notebook::image_path(int n) const { return folder + "/images/" + std::to_string(n) + ".png"; }

std::string Notebook::paste_image() {
    Image img = clipboard ? clipboard() : Image{};
    if (img.rgba.empty() || folder.empty()) return "";
    for (size_t i = 3; i < img.rgba.size(); i += 4) img.rgba[i] = 255;  // some programs copy with no opacity at all
    std::error_code e;
    fs::create_directories(folder + "/images", e);
    int n = 1;  // after the last one: a number is never used again while its picture is there
    for (const auto& f : fs::directory_iterator(folder + "/images", e)) n = std::max(n, std::atoi(f.path().stem().string().c_str()) + 1);
    if (!save_png(image_path(n), img)) return notes.error = "Não consegui guardar a imagem em " + image_path(n), "";
    return TAG + std::to_string(n) + "]";
}

std::string Notebook::everything() const {
    std::string out = notes.text, said;
    for (const Step& s : steps)
        if (const auto a = answers.find(s.text); a != answers.end() && (a->second.worked || !a->second.note.empty()))
            said += "- " + s.text + (a->second.worked ? ": deu certo" : "") + "\n" + (a->second.note.empty() ? "" : "  " + a->second.note + "\n");
    if (!said.empty()) out += (out.empty() ? "" : "\n\n") + std::string("Próximos passos:\n") + said;
    const std::vector<int> pictures = images_in(out);
    if (!pictures.empty()) out += "\n\nImagens:\n";
    for (int n : pictures) out += std::to_string(n) + ": " + image_path(n) + "\n";
    return out;
}

bool Notebook::empty() const { return everything().empty(); }

void Notebook::send() {
    if (!write_whole(folder + "/send.txt", everything())) notes.error = "Não consegui enviar";
}

bool Notebook::sent() const {
    std::error_code e;
    return fs::exists(folder + "/send.txt", e);
}

bool Notebook::listening() const {
    std::error_code e;
    const auto beat = fs::last_write_time(folder + "/listening", e);  // touched every 5 s by listen.py
    return !e && fs::file_time_type::clock::now() - beat < std::chrono::seconds(20);
}
