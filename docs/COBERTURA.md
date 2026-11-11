# Lista de cobertura da arquitetura

Estados: DECIDIDO, ADIADO (motivo), DESCARTADO, ABERTO. O planejamento só termina sem nenhum ABERTO. Detalhes em `DECISOES.md`.

| Área | Estado | Resumo |
|---|---|---|
| Linguagens (C++, Lua, mini-linguagens) | DECIDIDO | |
| Plataformas | DECIDIDO | PC/Steam; consoles descartados |
| Multijogador | DECIDIDO | 2–8, rede da Steam |
| Determinismo | DECIDIDO | |
| Modelo de cena | DECIDIDO | objetos com componentes, dados no C++ |
| Fronteira C++/Lua | ABERTO | dono dos objetos e custo das chamadas definidos; falta a interface |
| Vídeo, janela, som, controle | DECIDIDO | SDL3 |
| Física | DECIDIDO | Jolt |
| Saves, fases e migração | DECIDIDO | |
| Versão da engine por jogo | DECIDIDO | |
| Máquina de referência | DECIDIDO | Steam Deck |
| Conversa do Claude com o jogo rodando (perguntas, comandos, registros) | ABERTO | protótipo |
| Fotos de teste iguais em qualquer placa (vídeo simulado no processador) | ABERTO | protótipo |
| Formatos de arte (glTF), conversão, empacotamento, recarregar sem fechar | ABERTO | protótipo |
| Build (CMake, compilador), testes automáticos no GitHub | ABERTO | protótipo |
| Métricas automáticas e limites | ABERTO | protótipo |
| Interface (menus, HUD), fontes, tradução | ABERTO | |
| Animação de personagens | ABERTO | |
| Caminhos dos inimigos (navegação) | ABERTO | |
| Som 3D | ABERTO | |
| Visualizador de fases para o dono | ABERTO | |
| Controle de licenças das bibliotecas | ABERTO | |
| Licença da engine | ADIADO | só importa se for compartilhada |
| Mods | ADIADO | base pronta; decidir no primeiro jogo |
| Consoles | DESCARTADO | cuidados baratos mantidos |
