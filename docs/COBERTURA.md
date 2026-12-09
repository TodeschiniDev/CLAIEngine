# Lista de cobertura da arquitetura

Estados: DECIDIDO, ADIADO (motivo), DESCARTADO, ABERTO. O planejamento só termina sem nenhum ABERTO. Detalhes em `DECISOES.md`.

| Área | Estado | Resumo |
|---|---|---|
| Linguagens (C++, Lua, mini-linguagens) | DECIDIDO | |
| Plataformas | DECIDIDO | PC/Steam; consoles descartados |
| Multijogador | DESCARTADO | decisão do dono (07/12/2026): um jogador; determinismo mantido |
| Determinismo | DECIDIDO | |
| Modelo de cena | DECIDIDO | objetos com componentes, dados no C++ |
| Fronteira C++/Lua | DECIDIDO | protótipo 2 |
| Vídeo, janela, som, controle | DECIDIDO | SDL3 |
| Física | DECIDIDO | Jolt |
| Saves, fases e migração | DECIDIDO | |
| Versão da engine por jogo | DECIDIDO | |
| Máquina de referência | DECIDIDO | Steam Deck |
| Teste real no Steam Deck | ADIADO | dono pode pegar um emprestado no futuro; até lá, o Linux do GitHub é o mais próximo |
| Conversa do Claude com o jogo rodando (perguntas, comandos) | DECIDIDO | protótipo 1 |
| Registros do jogo (log) e replay de partidas | DECIDIDO | protótipo 2 |
| Fotos de teste iguais em qualquer placa (vídeo simulado no processador) | DECIDIDO | protótipo 3 |
| Formatos de arte (glTF) e recarregar sem fechar | DECIDIDO | protótipo 3 |
| Empacotar a arte para o jogo final | ADIADO | decidir quando houver jogo para distribuir |
| Build no Windows (CMake, compilador) | DECIDIDO | protótipo 1 |
| Build no Linux e testes automáticos no GitHub | DECIDIDO | GitHub Actions: Windows + Linux + comparação de determinismo |
| Métricas automáticas e limites | DECIDIDO | `tools/metrics.py`, a cada envio |
| Interface (menus, HUD), fontes, tradução | DECIDIDO | no código: texto, `panel{}`, menus, `strings{}`; Clay quando os menus crescerem |
| Animação de personagens | DECIDIDO | no código (08/12/2026): ozz + ufbx; só apresentação |
| Caminhos dos inimigos (navegação) | DECIDIDO | no código: Recast/Detour |
| Som 3D | DECIDIDO | miniaudio no código (sons gerados, teste por números); som 3D quando um jogo pedir |
| Visualizador de fases para o dono | DECIDIDO | protótipo 4 |
| Controle de licenças das bibliotecas | DECIDIDO | lista em `docs/LICENCAS.md` |
| Licença da engine | ADIADO | só importa se for compartilhada |
| Mods | ADIADO | base pronta (`tuning.lua` já é um primeiro passo); decidir quando um jogo for distribuído |
| Consoles | DESCARTADO | cuidados baratos mantidos |

## Fase 2: ação em terceira pessoa em mundo aberto (reaberta em 07/12/2026)
Direção do dono: lutar, atirar, dirigir, explorar num mundo aberto de porte médio; um jogador; ferramentas que o dono e o Claude usam igual; assets trazidos pelo dono; blocagem trocada pelo asset final sem refazer regras. Ordem: de cima para baixo (os primeiros moldam os outros). Detalhes: `decisoes/mundo-aberto.md`.

| Área | Estado | Resumo |
|---|---|---|
| Nomes em inglês no código | DECIDIDO | feito em 07/12/2026 (engine `v0.6`); comentários e mensagens conforme os arquivos forem mexidos |
| Medidas padrão e arquétipos (blocagem → asset final) | DECIDIDO | 1 unidade = 1 m; `archetype{}` troca a blocagem pelo `.glb` (p5); texturas ainda não |
| Ferramentas como comandos de texto + editor visual | ABERTO | dono e Claude usam os mesmos comandos; desfazer pela lista de comandos |
| Caminho dos assets (formatos, importação, onde guardar, licença de cada um) | DECIDIDO | glTF (.glb); fora do git, na máquina do dono; sem o asset, cai na blocagem; ficha por asset ao entrar o primeiro |
| Máquina-alvo e orçamento de desempenho | DECIDIDO | Steam Deck; buscar o máximo, nunca abaixo de 30 quadros (33 ms); testes de desempenho no p5 |
| Robôs que jogam (testes de jogabilidade) | DECIDIDO | `robot{}` com roteiro, comandos na fila (p5); mais tipos de robô quando um marco pedir |
| Mundo em pedaços, terreno, coordenadas longe da origem | DECIDIDO | p5: pedaços ao andar, determinístico Win × Linux; até ~4 km sem mudar a origem |
| Desenho para terceira pessoa (materiais, sombras, muitos objetos, distância) | ABERTO | lotes e corte feitos; medido no PC do dono sem quadro acima de 33 ms (p5); faltam sombras e texturas |
| Personagem: controle, câmera no ombro, animação (ozz) | DECIDIDO | p5: cápsula, câmera no ombro, animação (`decisoes/animacao.md`); falta mirar/atirar (vai com o combate) e IK de pé |
| Travessia (escalar, pular obstáculos) | ADIADO | animações na inbox (Universal Traversal, esqueleto do Unreal); falta detectar a borda e prender o corpo nela. Depois do combate |
| Motion matching (e a versão "learned", Holden et al. 2020) | ADIADO | precisa de horas de captura com licença comercial; temos clipes curtos da Mixamo (`decisoes/animacao.md`) |
| Veículos | ABERTO | Jolt já tem carro determinístico |
| Combate e tiro | ABERTO | pode esperar o marco que pedir |
| Inimigos: percepção, comportamento, caminhos em mundo grande | ABERTO | pode esperar o marco que pedir |
| Salvar o jogo num mundo aberto | ABERTO | base decidida (versão e migração); falta o que se salva |
| Interface: HUD, mapa, menus | ABERTO | Clay quando os menus crescerem |
| Som 3D e música | ABERTO | miniaudio já tem som 3D |
| Medir o experimento (engine para IA × Unity) | DECIDIDO | o dono compara pela experiência (desenvolve no Unity ao mesmo tempo) |

## Estado do planejamento
Fase 1 concluída em 11/11/2026 (Faroleiros entregue em 12/11/2026). Fase 2 reaberta em 07/12/2026: termina quando nenhum item acima estiver ABERTO. Decisões no papel ganham prova quando entrarem no código.
