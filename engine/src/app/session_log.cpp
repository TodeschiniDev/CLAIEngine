#include "app.h"
#include <chrono>
#include <cstdio>
#include <fstream>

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
