#pragma once
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

// Compila um shader GLSL para SPIR-V com o glslang (baixado por ferramentas/baixar.py).
// Devolve "" se deu certo, ou a mensagem de erro do glslang (curta).
inline std::string compilar_shader(const std::string& fonte, const std::string& destino) {
    std::string log = destino + ".log";
    std::string cmd = "\"\"" CLAI_GLSLANG "\" -V \"" + fonte + "\" -o \"" + destino + "\" > \"" + log + "\" 2>&1\"";
#ifndef _WIN32
    cmd = cmd.substr(1, cmd.size() - 2);  // so o Prompt de Comando precisa das aspas externas
#endif
    if (std::system(cmd.c_str()) == 0) return "";
    std::ifstream f(log);
    std::stringstream ss;
    ss << f.rdbuf();
    std::string erro = ss.str();
    size_t p = erro.find("ERROR");
    return p == std::string::npos ? erro : erro.substr(p, 300);
}
