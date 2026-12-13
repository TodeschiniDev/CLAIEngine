#include "app.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace {
std::string file;
auto began = std::chrono::steady_clock::now();
}  // namespace

void session_log_open(const std::string& path) {
    file = path, began = std::chrono::steady_clock::now();
    std::ofstream(file, std::ios::binary | std::ios::trunc);
}

void session_log(const std::string& text) {
    std::printf("%s\n", text.c_str()), std::fflush(stdout);
    if (file.empty()) return;
    char at[32];
    std::snprintf(at, sizeof at, "[%7.1f s] ", std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count());
    std::ofstream(file, std::ios::binary | std::ios::app) << at << text << "\n";
}

void error_box(const std::string& title, const std::string& text) {
#ifdef _WIN32
    auto wide = [](const std::string& s) {
        std::wstring w(size_t(MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0)), 0);
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), int(w.size()));
        return w;
    };
    MessageBoxW(nullptr, wide(text).c_str(), wide(title).c_str(), MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
#else
    (void)title, (void)text;  // the terminal has it
#endif
}
