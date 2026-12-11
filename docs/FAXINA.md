# Periodic cleanup

When: by event, not calendar.
1. End of each phase in `COBERTURA.md`.
2. Metrics warn: > 20 commits since the last cleanup.
3. A document metric warns.

Steps (in order; note changes in the commit):
1. `DECISOES.md` true to `decisoes/`; nothing twice; short lines.
2. `CLAUDE.md` short and true (state, paths, rules).
3. `COBERTURA.md`: right states.
4. Prototype READMEs: right numbers and commands.
5. Metrics warnings: fix, or justify in `decisoes/ferramentas.md`.
6. Claude memory: drop old and duplicate.
7. Code: files growing too much, dead code, duplication.
8. Recorded risks: any urgent now? Tell the owner.
9. Close: commit "Faxina N" tagged `faxina-N` (resets the count) + one history line below.

## History
- Faxina 8 (11/12/2026, 22 commits: tuning panel, Ctrl+click window, traversal, glass break, vision): direction docs rewritten in terse English (owner never reads them; CLAUDE.md, DECISOES, COBERTURA, FAXINA, visao-bases); CI rule: push without waiting, tag after success; `editor.cpp` 293 → 278 (`editor_pick.cpp`); CI memory updated. Risks: none urgent; slice-2 plan awaiting owner.
- Faxina 7 (10/12/2026, 23 registros: estradas, calçadas, "Jogador aqui", texturas REQ-01, vitrine ENG-01, relevo `_N`): arquivos no teto divididos (`app.cpp` 299 → 267 com a foto em `app_photo.cpp`; `test_graphics.cpp` 299 → 269 com os controles em `test_controls.cpp`; malhas das ruas saíram de `terrain_draw.cpp` para `road_mesh.cpp`); carregar os shaders num lugar só (`load_engine_shaders`, usado também pela vitrine); ajudante de teste duplicado removido; `.pyc` do modelador fora do git (`__pycache__/` no .gitignore); DECISOES com seção Arte e formatos certos (FBX com textura, .glb só cor); COBERTURA: os 23 itens decididos da fase 1 numa linha (documentos iniciais voltaram para baixo de 15 KB); READMEs do p5 e da engine com estradas, Jogador aqui e ferramentas; memória da cópia dos arquivos do dono (pasta `game/` inteira). Riscos revistos: sem prova no Linux desde `v0.9.23` (cota do GitHub) — cresce a cada versão; REQ-02 entregue esperando conferência na engine.
- Faxina 6 (09/12/2026, 23 registros: colisão, Fatia1, grade, terreno, estradas, painéis): DECISOES e COBERTURA no estado atual (multijogador adiado, editor com pincel, estradas e painéis; etapa 2 da fatia feita, menos peças por área); fatia-1.md enxuto; comandos de estrada saíram de `edits.cpp` (`edits_roads.cpp`, ajudantes de texto em `edits_text.h`, sem cópia); memória da cópia dos arquivos do dono vale para p5 e Fatia1. Riscos revistos, nenhum urgente: `app.cpp` (294) e `test_graphics.cpp` (297) perto do limite, dividir na próxima mexida; documentos iniciais no teto (15,0 KB): cada decisão nova pede enxugar outra.
- Faxina 5 (08/12/2026, 30 registros do personagem animado): animação ganhou `decisoes/animacao.md` (estado atual, sem o histórico das rodadas) e saiu de `apresentacao.md` (8,8 → 3,6 KB); DECISOES com seção de animação e `game.*`; cobertura enxuta (resumos da fase 1 repetiam DECISOES); estado no CLAUDE.md (`v0.8.7`, p5); READMEs com controle e personagem; `animator.cpp` dividido (IK em `animator_ik.cpp`); maior arquivo: `test_graphics.cpp`, 297. Riscos revistos, nenhum urgente: ajuste visual por fotos é caro (editor é o próximo passo); `test_graphics.cpp` perto do limite; testes do personagem real só na máquina do dono.
- Faxina 1 (11/11/2026, fim da fase 1): decisões em camadas, testes do p2 divididos por assunto (aviso das métricas resolvido), ordem da cobertura limpa, regra da faxina criada.
- Faxina 2 (11/11/2026, fim dos protótipos): visualizador registrado; ordem da cobertura reduzida às 4 escolhas no papel; script.cpp do p4 dividido (aviso resolvido); riscos abertos revistos, nenhum urgente.
- Faxina 4 (12/11/2026, fim do primeiro jogo): estado no CLAUDE.md (engine v0.5.1, 4 marcos); cobertura da interface e dos mods atualizada; README da engine com `src/audio/`; leitura de cor e de texto da fase reunida em `lua_support.h` (havia três cópias); maior arquivo com 240 linhas; riscos revistos, nenhum urgente (empacotar fonte e shaders para distribuir; equilíbrio do jogo nas mãos do dono pelos ajustes; cada sombra recalcula o caminho inteiro a cada passo).
- Faxina 3 (12/11/2026, fim do marco 2 do Faroleiros): menção ao SDL atualizada (entrada.cpp), estado no CLAUDE.md atualizado; código sem arquivo perto do limite (maior: video.cpp, 252); riscos revistos: nenhum urgente (cota do GitHub e caixotes fora do mapa de caminhos, ambos anotados).
