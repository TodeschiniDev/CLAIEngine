# Lista de cobertura da arquitetura

Estados: DECIDIDO, ADIADO (motivo), DESCARTADO, ABERTO. O planejamento só termina sem nenhum ABERTO. Detalhes em `DECISOES.md`.

| Área | Estado | Resumo |
|---|---|---|
| Fase 1, 23 áreas | DECIDIDO | Linguagens; plataformas; determinismo; cena; C++/Lua; vídeo, janela, som, controle; física; saves e migração; versão da engine por jogo; máquina de referência; conversa com o jogo; log e replay; fotos de teste iguais em toda placa; glTF e recarga; build Windows e Linux, testes no GitHub; métricas; interface, fontes, tradução; animação; navegação; som 3D; visualizador; licenças. Protótipos 1 a 4; detalhes em `DECISOES.md` |
| Multijogador | ADIADO | dono (09/12/2026): cooperativo online possível depois; determinismo mantido |
| Teste real no Steam Deck | ADIADO | dono pode pegar um emprestado no futuro; até lá, o Linux do GitHub é o mais próximo |
| Empacotar a arte para o jogo final | ADIADO | decidir quando houver jogo para distribuir |
| Licença da engine | ADIADO | só importa se for compartilhada |
| Mods | ADIADO | base pronta (`tuning.lua` já é um primeiro passo); decidir quando um jogo for distribuído |
| Consoles | DESCARTADO | cuidados baratos mantidos |

## Fase 2: ação em terceira pessoa em mundo aberto (reaberta em 07/12/2026)
Direção do dono: lutar, atirar, dirigir, explorar num mundo aberto de porte médio; um jogador; assets do dono. Prioridade: o que a fatia jogável pede (`decisoes/fatia-1.md`). Detalhes: `decisoes/mundo-aberto.md`.

| Área | Estado | Resumo |
|---|---|---|
| Nomes em inglês no código | DECIDIDO | feito em 07/12/2026 (`v0.6`); comentários conforme os arquivos forem mexidos |
| Medidas padrão e arquétipos (blocagem → asset final) | DECIDIDO | 1 unidade = 1 m; `archetype{}` e `kit{}` trocam a blocagem pelo modelo, com texturas |
| Ferramentas como comandos de texto + editor visual | DECIDIDO | `decisoes/editor.md`; pincel, estradas e painéis feitos; prédio a fazer |
| Caminho dos assets (formatos, importação, onde guardar, licença de cada um) | DECIDIDO | FBX e .glb fora do git; sem o asset, blocagem; origem em `docs/assets.md` |
| Máquina-alvo e orçamento de desempenho | DECIDIDO | Steam Deck; buscar o máximo, nunca abaixo de 30 quadros (33 ms); testes de desempenho no p5 |
| Robôs que jogam (testes de jogabilidade) | DECIDIDO | `robot{}` com roteiro e comandos na fila; mais tipos quando um marco pedir |
| Mundo em pedaços, terreno, coordenadas longe da origem | DECIDIDO | p5: pedaços ao andar, determinístico Win × Linux; até ~4 km sem mudar a origem |
| Desenho para terceira pessoa (materiais, sombras, muitos objetos, distância) | ABERTO | lotes, corte, texturas, sombras, relevo `_N`, brilho `_R` e luz do céu por direção (`materiais.md`); falta medir a área urbana |
| Prédios, interiores, luz com ciclo de dia | ABERTO | plano em `decisoes/predios.md` (etapas 3 a 5 da fatia) |
| Personagem: controle, câmera no ombro, animação (ozz) | DECIDIDO | p5: cápsula, câmera no ombro, animação (`decisoes/animacao.md`); falta mirar/atirar (vai com o combate) e IK de pé |
| Travessia (escalar, pular obstáculos) | ADIADO | animações na inbox; falta detectar a borda e prender o corpo. Depois do combate |
| Motion matching | ADIADO | precisa de horas de captura com licença comercial (`decisoes/animacao.md`) |
| Veículos | ABERTO | Jolt já tem carro determinístico |
| Combate e tiro | ABERTO | passo D da fatia de infiltração (`fatia-1.md`): abordagem livre, tem que ser bom |
| Inimigos: percepção, comportamento, caminhos em mundo grande | ABERTO | A1, A2 feitos (`soldados.md`); mundo todo em ladrilhos adiado (cidade maior) |
| Salvar o jogo num mundo aberto | ABERTO | base decidida (versão e migração); falta o que se salva |
| Interface: HUD, mapa, menus | ABERTO | Clay quando os menus crescerem |
| Som 3D e música | ABERTO | miniaudio já tem som 3D |
| Medir o experimento (engine para IA × Unity) | DECIDIDO | o dono compara pela experiência (desenvolve no Unity ao mesmo tempo) |

## Estado do planejamento
Fase 1 concluída em 11/11/2026 (Faroleiros entregue em 12/11/2026). Fase 2 reaberta em 07/12/2026: termina quando nenhum item acima estiver ABERTO. Decisões no papel ganham prova quando entrarem no código.
