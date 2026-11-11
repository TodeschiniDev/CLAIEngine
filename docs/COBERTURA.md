# Lista de cobertura da arquitetura

Estados: DECIDIDO, ADIADO (motivo), DESCARTADO, ABERTO. O planejamento só termina sem nenhum ABERTO. Detalhes em `DECISOES.md`.

| Área | Estado | Resumo |
|---|---|---|
| Linguagens (C++, Lua, mini-linguagens) | DECIDIDO | |
| Plataformas | DECIDIDO | PC/Steam; consoles descartados |
| Multijogador | DECIDIDO | 2–8, rede da Steam |
| Determinismo | DECIDIDO | |
| Modelo de cena | DECIDIDO | objetos com componentes, dados no C++ |
| Fronteira C++/Lua | DECIDIDO | protótipo 2: objeto por número, funções `jogo.*`, custo medido (0,13 ms/passo com 500 objetos) |
| Vídeo, janela, som, controle | DECIDIDO | SDL3 |
| Física | DECIDIDO | Jolt |
| Saves, fases e migração | DECIDIDO | |
| Versão da engine por jogo | DECIDIDO | |
| Máquina de referência | DECIDIDO | Steam Deck |
| Conversa do Claude com o jogo rodando (perguntas, comandos) | DECIDIDO | protótipo 1: TCP local, uma linha por pergunta |
| Registros do jogo (log) e replay de partidas | DECIDIDO | protótipo 2: fila de entradas, replay em texto com marcas, `registros N` |
| Fotos de teste iguais em qualquer placa (vídeo simulado no processador) | ABERTO | protótipo |
| Formatos de arte (glTF), conversão, empacotamento, recarregar sem fechar | ABERTO | protótipo |
| Build no Windows (CMake, compilador) | DECIDIDO | protótipo 1 |
| Build no Linux e testes automáticos no GitHub | DECIDIDO | GitHub Actions: Windows + Linux + comparação de determinismo |
| Métricas automáticas e limites | DECIDIDO | `ferramentas/metricas.py`, a cada envio |
| Interface (menus, HUD), fontes, tradução | ABERTO | |
| Animação de personagens | ABERTO | |
| Caminhos dos inimigos (navegação) | ABERTO | |
| Som 3D | ABERTO | |
| Visualizador de fases para o dono | ABERTO | |
| Controle de licenças das bibliotecas | DECIDIDO | lista em `docs/LICENCAS.md` |
| Licença da engine | ADIADO | só importa se for compartilhada |
| Mods | ADIADO | base pronta; decidir no primeiro jogo |
| Consoles | DESCARTADO | cuidados baratos mantidos |

## Ordem dos itens abertos (11/11/2026, decidida pelo Claude por delegação do dono)
Critério: primeiro o que pode derrubar o plano; por último o que tem solução pronta no mercado.
1. ~~Protótipo 2~~ (feito em 11/11/2026), sem tela: fronteira C++/Lua, física Jolt 3D, matemática própria (seno, raiz, rotações) igual em Windows e Linux, custo das chamadas Lua.
2. ~~Registros e replay~~ (feito em 11/11/2026).
3. ~~Métricas automáticas~~ (feito em 11/11/2026).
4. Protótipo 3: fotos de teste iguais em qualquer placa + glTF + recarregar sem fechar.
5. Visualizador de fases (depende do 4).
6. No papel, a qualquer momento: animação (ozz-animation?), navegação (Recast/Detour?), som 3D, interface/fontes/tradução. Conferir licença e determinismo de cada biblioteca antes de recomendar.
