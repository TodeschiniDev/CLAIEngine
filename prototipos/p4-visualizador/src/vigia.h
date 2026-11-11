#pragma once
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

// Percebe arquivos alterados (pela data de modificacao). Para recarregar sem fechar o jogo.
class Vigia {
public:
    void vigiar(const std::string& caminho) { itens.push_back({caminho, data(caminho)}); }

    // Lista dos arquivos que mudaram desde a ultima consulta.
    std::vector<std::string> mudados() {
        std::vector<std::string> r;
        for (Item& i : itens) {
            auto agora = data(i.caminho);
            if (agora != i.visto) {
                i.visto = agora;
                r.push_back(i.caminho);
            }
        }
        return r;
    }

private:
    using Data = std::filesystem::file_time_type;
    struct Item {
        std::string caminho;
        Data visto;
    };
    static Data data(const std::string& c) {
        std::error_code e;
        auto d = std::filesystem::last_write_time(c, e);
        return e ? Data{} : d;
    }
    std::vector<Item> itens;
};
