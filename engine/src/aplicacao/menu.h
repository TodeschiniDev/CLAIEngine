#pragma once
#include "mundo.h"
#include "video.h"
#include <string>
#include <vector>

// Menus da janela: inicio (menu_inicial{} da fase), pausa e fim de partida. So apresentacao: a escolha
// que muda a partida vira entrada na fila (comando do "jogador 0"). Testavel sem tela.
class Menus {
public:
    enum class Modo { jogando, inicio, pausa, fim };
    Modo modo() const { return estado; }
    bool aberto() const { return estado != Modo::jogando; }

    void abrir_inicio(const MenuInicial& m);  // sem menu_inicial: comeca jogando
    void abrir_pausa();
    void abrir_fim(const std::string& chave);
    void fechar() { estado = Modo::jogando; }

    // Le os controles com o menu aberto. Devolve o que fazer: "" (nada), "continuar", "recomecar",
    // "sair", "inicio" (partida nova pelo menu inicial) ou "jogar <comando>".
    std::string tratar(const Controles& c);
    std::string escolher(size_t n);  // opcao n (1 = primeira), como se confirmasse; "" se nao houver

    Tela desenhar(const Textos& t, const Fonte& f, int largura, int altura) const;
    std::string descrever(const Textos& t) const;  // para a conversa: "Pausado: [Continuar] Recomeçar Sair"

private:
    Modo estado = Modo::jogando;
    std::string titulo;
    std::vector<std::pair<std::string, std::string>> opcoes;  // chave de texto, acao
    size_t escolhida = 0;
    void abrir(Modo m, std::string t, std::vector<std::pair<std::string, std::string>> o);
};
