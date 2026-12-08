# Caminhos dos inimigos (navegação)

Decidida no papel em 11/11/2026; no código em 12/11/2026 (marco 2 do Faroleiros).

- Recast & Detour 1.6 (zlib), padrão da indústria. Custo: médio.
- Ao contrário de animação e som, os caminhos mudam a partida: precisam ser determinísticos.
- ~~O mapa é gerado na compilação e salvo como dado.~~ Mudou em 12/11/2026: o mapa é feito ao carregar a fase, só com os objetos parados (caixas alinhadas aos eixos; esfera parada vira a caixa em volta). Motivo: uma ferramenta e um arquivo a menos, e a fase muda sem passo extra. A impressão do mapa entra no `--impressao`, que o GitHub compara entre Windows e Linux. Se um dia divergir, volta ao arquivo pronto (custo baixo).
- Ajustes para repetir igual: o `qsort` do Recast/Detour (cada sistema ordena empates de um jeito) é trocado por uma ordenação estável via `engine/src/simulation/recast_config.h`, incluído à força, sem mexer no código deles. O `cosf` do Recast só decide a inclinação máxima; com caixas alinhadas, as faces são retas (0 ou 90 graus) e o resultado não depende dele.
- Uso: `navigation { radius, height, step_height, size, cell }` na fase; `game.heading(self, x, y, z)` dá a direção no chão e quantos metros faltam (nil sem caminho); na conversa, `path <name> x y z`. `game.nearby(self, radius)` lista os objetos próximos (para desviar de caixotes, e depois para as lanternas).
- Objetos que se mexem (caixotes empurrados) não entram no mapa: quem anda desvia deles pela física. Mapa que se atualiza (DetourTileCache) fica para quando fizer falta.
- As consultas (achar caminho) rodam dentro do passo da simulação, num núcleo só, em ordem fixa, com o nosso sorteio com semente.
- Risco: o Detour não promete determinismo entre sistemas. Usa contas simples (raiz, arredondamento), que com `-ffp-contract=off` devem repetir, mas isso não está provado. Ao entrar: teste obrigatório Windows × Linux no GitHub, como no protótipo 2.
- Plano B se falhar: o fork "recastnavigation-deterministic" (usado pelo recastnavigation-rs) ou, para fases pequenas, A* próprio em grade com números inteiros.
- Descartado: cada máquina calcular caminhos à parte sem prova (o multijogador dessincronizaria).
