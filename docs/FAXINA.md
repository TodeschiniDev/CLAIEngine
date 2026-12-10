# Faxina periódica

Quando: por evento, não por calendário (o ritmo do projeto varia muito).
1. Ao fim de cada fase da ordem em `COBERTURA.md`.
2. Quando as métricas avisarem: mais de 20 registros no git desde a última faxina (cerca de 6 entregas).
3. Quando uma métrica de documento der aviso.

Roteiro (nessa ordem; anotar no registro do git o que mudou):
1. `DECISOES.md` fiel aos detalhes em `decisoes/`; nada dito duas vezes; linhas curtas.
2. `CLAUDE.md` curto e verdadeiro (estado, caminhos, regras).
3. `COBERTURA.md`: estados certos; tirar da ordem o que terminou.
4. READMEs dos protótipos com números e comandos certos.
5. Avisos das métricas: resolver, ou justificar por escrito em `decisoes/ferramentas.md`.
6. Memória do Claude: tirar o velho e o duplicado.
7. Código: arquivos crescendo demais, código morto, duplicação entre módulos.
8. Riscos registrados: algum virou urgente? Avisar o dono.
9. Fechar: registro "Faxina N" no git com a marca `faxina-N` (zera a contagem) e uma linha no histórico abaixo.

## Histórico
- Faxina 7 (10/12/2026, 23 registros: estradas, calçadas, "Jogador aqui", texturas REQ-01, vitrine ENG-01, relevo `_N`): arquivos no teto divididos (`app.cpp` 299 → 267 com a foto em `app_photo.cpp`; `test_graphics.cpp` 299 → 269 com os controles em `test_controls.cpp`; malhas das ruas saíram de `terrain_draw.cpp` para `road_mesh.cpp`); carregar os shaders num lugar só (`load_engine_shaders`, usado também pela vitrine); ajudante de teste duplicado removido; `.pyc` do modelador fora do git (`__pycache__/` no .gitignore); DECISOES com seção Arte e formatos certos (FBX com textura, .glb só cor); COBERTURA: os 23 itens decididos da fase 1 numa linha (documentos iniciais voltaram para baixo de 15 KB); READMEs do p5 e da engine com estradas, Jogador aqui e ferramentas; memória da cópia dos arquivos do dono (pasta `game/` inteira). Riscos revistos: sem prova no Linux desde `v0.9.23` (cota do GitHub) — cresce a cada versão; REQ-02 entregue esperando conferência na engine.
- Faxina 6 (09/12/2026, 23 registros: colisão, Fatia1, grade, terreno, estradas, painéis): DECISOES e COBERTURA no estado atual (multijogador adiado, editor com pincel, estradas e painéis; etapa 2 da fatia feita, menos peças por área); fatia-1.md enxuto; comandos de estrada saíram de `edits.cpp` (`edits_roads.cpp`, ajudantes de texto em `edits_text.h`, sem cópia); memória da cópia dos arquivos do dono vale para p5 e Fatia1. Riscos revistos, nenhum urgente: `app.cpp` (294) e `test_graphics.cpp` (297) perto do limite, dividir na próxima mexida; documentos iniciais no teto (15,0 KB): cada decisão nova pede enxugar outra.
- Faxina 5 (08/12/2026, 30 registros do personagem animado): animação ganhou `decisoes/animacao.md` (estado atual, sem o histórico das rodadas) e saiu de `apresentacao.md` (8,8 → 3,6 KB); DECISOES com seção de animação e `game.*`; cobertura enxuta (resumos da fase 1 repetiam DECISOES); estado no CLAUDE.md (`v0.8.7`, p5); READMEs com controle e personagem; `animator.cpp` dividido (IK em `animator_ik.cpp`); maior arquivo: `test_graphics.cpp`, 297. Riscos revistos, nenhum urgente: ajuste visual por fotos é caro (editor é o próximo passo); `test_graphics.cpp` perto do limite; testes do personagem real só na máquina do dono.
- Faxina 1 (11/11/2026, fim da fase 1): decisões em camadas, testes do p2 divididos por assunto (aviso das métricas resolvido), ordem da cobertura limpa, regra da faxina criada.
- Faxina 2 (11/11/2026, fim dos protótipos): visualizador registrado; ordem da cobertura reduzida às 4 escolhas no papel; script.cpp do p4 dividido (aviso resolvido); riscos abertos revistos, nenhum urgente.
- Faxina 4 (12/11/2026, fim do primeiro jogo): estado no CLAUDE.md (engine v0.5.1, 4 marcos); cobertura da interface e dos mods atualizada; README da engine com `src/audio/`; leitura de cor e de texto da fase reunida em `lua_support.h` (havia três cópias); maior arquivo com 240 linhas; riscos revistos, nenhum urgente (empacotar fonte e shaders para distribuir; equilíbrio do jogo nas mãos do dono pelos ajustes; cada sombra recalcula o caminho inteiro a cada passo).
- Faxina 3 (12/11/2026, fim do marco 2 do Faroleiros): menção ao SDL atualizada (entrada.cpp), estado no CLAUDE.md atualizado; código sem arquivo perto do limite (maior: video.cpp, 252); riscos revistos: nenhum urgente (cota do GitHub e caixotes fora do mapa de caminhos, ambos anotados).
