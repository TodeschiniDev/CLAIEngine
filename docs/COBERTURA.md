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
| Teste real no Steam Deck | ADIADO | dono pode pegar um emprestado no futuro; até lá, o Linux do GitHub é o mais próximo |
| Conversa do Claude com o jogo rodando (perguntas, comandos) | DECIDIDO | protótipo 1: TCP local, uma linha por pergunta |
| Registros do jogo (log) e replay de partidas | DECIDIDO | protótipo 2: fila de entradas, replay em texto com marcas, `registros N` |
| Fotos de teste iguais em qualquer placa (vídeo simulado no processador) | DECIDIDO | protótipo 3: lavapipe, idênticas em Windows e Linux |
| Formatos de arte (glTF) e recarregar sem fechar | DECIDIDO | protótipo 3 |
| Empacotar a arte para o jogo final | ADIADO | decidir quando houver jogo para distribuir |
| Build no Windows (CMake, compilador) | DECIDIDO | protótipo 1 |
| Build no Linux e testes automáticos no GitHub | DECIDIDO | GitHub Actions: Windows + Linux + comparação de determinismo |
| Métricas automáticas e limites | DECIDIDO | `ferramentas/metricas.py`, a cada envio |
| Interface (menus, HUD), fontes, tradução | DECIDIDO | no código: texto (stb_truetype), `painel{}`, menus (início, pausa, fim), `textos{}` por idioma. Clay fica para quando os menus crescerem |
| Animação de personagens | DECIDIDO | no papel: ozz-animation; só apresentação |
| Caminhos dos inimigos (navegação) | DECIDIDO | no código (12/11/2026): Recast/Detour, mapa ao carregar; prova Win × Linux no `--impressao` |
| Som 3D | DECIDIDO | miniaudio no código (sons gerados, teste por números); som 3D quando um jogo pedir |
| Visualizador de fases para o dono | DECIDIDO | protótipo 4: janela, jogar, recarga, foto pela conversa |
| Controle de licenças das bibliotecas | DECIDIDO | lista em `docs/LICENCAS.md` |
| Licença da engine | ADIADO | só importa se for compartilhada |
| Mods | ADIADO | base pronta (`ajustes.lua` já é um primeiro passo); decidir quando um jogo for distribuído |
| Consoles | DESCARTADO | cuidados baratos mantidos |

## Estado do planejamento
Nenhum item ABERTO desde 11/11/2026: planejamento concluído. Decisões no papel ganham prova quando entrarem no código.
