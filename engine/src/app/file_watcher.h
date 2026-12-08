#pragma once
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

// Percebe arquivos alterados (pela data de modificacao). Para recarregar sem fechar o jogo.
class FileWatcher {
public:
    void watch(const std::string& path) { items.push_back({path, data(path)}); }

    // Lista dos arquivos que mudaram desde a ultima consulta.
    std::vector<std::string> changed() {
        std::vector<std::string> r;
        for (Item& i : items) {
            auto now = data(i.path);
            if (now != i.seen) {
                i.seen = now;
                r.push_back(i.path);
            }
        }
        return r;
    }

private:
    using Data = std::filesystem::file_time_type;
    struct Item {
        std::string path;
        Data seen;
    };
    static Data data(const std::string& c) {
        std::error_code e;
        auto d = std::filesystem::last_write_time(c, e);
        return e ? Data{} : d;
    }
    std::vector<Item> items;
};
