# Decisões da CLAIEngine (resumo)

Uma linha por decisão, com o custo de voltar atrás; detalhes em `docs/decisoes/<assunto>.md` (ler só o do assunto em pauta).

## Fundação — `decisoes/fundacao.md`
- Engine para o Claude criar jogos em texto; especializada em ação em terceira pessoa em mundo aberto, assets do dono; núcleo genérico e camada especializada; um repositório por jogo. Médio.
- C++ no núcleo; Lua 5.4 trancado na lógica; sem linguagem própria; vocabulário de conteúdo dentro do Lua. Alto.
- PC/Steam (Windows, Linux, Steam Deck; Proton como plano B no Deck); consoles descartados; Steam Deck é a máquina de referência. Médio.
- Um jogador; multijogador adiado (09/12/2026); simulação separada da imagem, estado copiável. Alto.
- Visão (11/12/2026): bases do jogador; invadir a de outro por arquivo de dados, sem rede no começo (`visao-bases.md`). Médio.
- Determinismo total, mantido sem multijogador (robôs que jogam, reproduzir defeitos, voltar no tempo); objetos com componentes, dados no C++, Lua sem estado. Alto.
- SDL3 (janela, controle, som, vídeo); Jolt (física); só licenças permissivas. Alto.
- Saves e fases com versão e migração; cada jogo fixa a versão da engine. Alto.
- Adiados: licença da engine; mods oficiais.

## Lua — `decisoes/lua.md`
- Compilado como C++, semente de hash fixa, sem os/io/require/load/corrotinas, globais trancadas. Médio.
- Comportamento sem estado verificado ao carregar; erros que ensinam. Médio.
- Fronteira: objeto como número, funções `game.*`, comportamentos por nome. Médio.

## Determinismo e física — `decisoes/determinismo.md`
- Valores nos objetos (`game.value`/`game.set`, número ou texto): parte do estado; é onde o Lua guarda o que precisa lembrar. Médio.
- Matemática própria (seno, exp, potência...) no C++ e no Lua; sem fusão de contas de ponto flutuante. Médio.
- Jolt 5.6.0 determinístico, visto só por `physics.cpp`; foto = estado + estado do Jolt. Alto.
- Criar/destruir em jogo: pedidos valem no fim do passo; corpos numerados pela engine; restaurar recria a física. Alto.

## Conversa, registros e replay — `decisoes/conversa-e-replay.md`
- Perguntas ao jogo por TCP local, uma linha cada; impressão digital do mundo. Baixo.
- Entradas por fila; partida sempre gravada; replay em texto aponta onde divergiu. Alto.
- Registros em memória, consultados com `registros N`. Baixo.

## Imagem — `decisoes/imagem.md`
- SDL3 + SDL_GPU, só Vulkan por enquanto; só a parte gráfica vê o SDL (lista nas métricas). Baixo.
- Fotos de teste pela placa simulada (lavapipe): idênticas no PC do dono, Windows e Linux. Médio.
- `attachment{}` (peça só de desenho, pode brilhar), `light{ edge }` (disco nítido), `game.in_beam` (feixe do farol na simulação). Baixo.
- glTF 2.0 (cgltf); shaders GLSL→SPIR-V (glslang); recarga de modelo e shaders com o jogo aberto. Baixo.

## Visualizador — `decisoes/visualizador.md`
- Janela com a fase na física de verdade; o dono joga pela fila de entradas; fase recarrega ao editar. Baixo.
- Travessia (pular barreira, janela): esqueleto do Unreal; `game.ray`, `game.solid`; corpo no trajeto medido do clipe (`travessia.md`). Baixo.
- Ajustes do dono: `tuning.lua` do jogo (`tuning{}`, `game.tuning`); `tunable{}` no painel e na janela do personagem (`ajustes-no-editor.md`). Baixo.
- Menus da janela (início pelo `start_menu{}`, pausa, fim por `game.finish`); escolha vira comando do jogador 0. Médio.

## Apresentação — `decisoes/apresentacao.md`
- Animação, som e interface só leem o mundo; ação do jogador vira entrada na fila; simulação nunca lê ossos. Alto.
- Som: miniaudio (teste sem caixa de som, perguntas em texto). Médio.
- Interface: vocabulário Lua + Clay (layout, no marco 4); texto por stb_truetype; `panel{}` já no código; tradução por chave. Médio.
- Som no código: receitas geradas (`sound{}`), `game.sound`, teste por números. Médio.

## Animação — `decisoes/animacao.md`
- ozz-animation + ufbx: FBX do dono lido direto ao carregar; pele na placa; só apresentação. Médio.
- Clipe escolhido pelo movimento (ritmo medido no clipe), pulo em 3 partes, armado de corpo inteiro ou só tronco. Baixo.
- Esqueleto diferente adaptado pelo papel dos ossos, como o Humanoid do Unity. Médio.
- Mão de apoio por IK: ponto e giro da pegada ficam no jogo, ângulo natural vem do clipe. Baixo.

## Navegação — `decisoes/navegacao.md`
- Recast/Detour 1.6.0; mapa feito ao carregar a fase, ordenação estável; mapa comparado Windows × Linux. Baixo.

## Primeiro jogo — `decisoes/primeiro-jogo.md`
- Faroleiros (escolha do dono): melancólico, formas simples + luz, dois na mesma tela primeiro, uma noite de ~10 min.
- Repositório próprio, engine por submódulo em versão marcada; 4 marcos entregues em 12/11/2026 (`v0.5`). Médio.

## Mundo aberto (fase 2) — `decisoes/mundo-aberto.md`
- Desempenho: buscar o máximo; nunca abaixo de 30 quadros por segundo no Steam Deck (33 ms por quadro). Alto.
- Assets do dono fora do git, na máquina dele; sem o asset, o arquétipo cai na blocagem (testes e GitHub rodam assim). Médio.
- 1 unidade = 1 metro, Y para cima; FBX (ufbx) com texturas, .glb só com cor; terreno em grade de alturas por pedaços; Dear ImGui nos editores. Médio.
- p5: `terrain{}` em pedaços, desenho em lote, `character{}`, `camera{}`. Médio.

## Arte — `decisoes/pedidos-de-modelos.md`, `decisoes/materiais.md`
- Realista como base (estilizada depois); pedidos REQ/ENG ao modelador, vitrine sem tela. Médio.
- Materiais: relevo `_N` e brilho `_R` (ruas, FBX), achados pelo nome; luz do céu por direção, a de baixo com a cor do chão em volta. Baixo.

## Editor — `decisoes/editor.md`
- Dentro da janela do jogo (Tab), só no PC de desenvolvimento; escreve `game/placed.lua`; tudo é comando de texto, com desfazer. Baixo.
- Relevo: regras + pincel; estradas (`estradas.md`, `estradas-encontros.md`); água (`agua.md`). Médio.
- Interface (`editor-interface.md`): layout livre salvo por pessoa; atalhos do Unity. Baixo.

## Fatia jogável 1 — `decisoes/fatia-1.md`
- Infiltração (dono, 10/12/2026): cidade tomada, recuperar informação; só soldados; alarme = fuga ou luta; abordagem livre; ordem soldados, furtivo, missão, combate, noite e prédios. Médio.
- Etapa 1 (v0.9.4): `kit{}`, texturas, sombras, colisão por caixas em arquivo no git. Etapa 2 até `v0.9.9`. Médio.

## Soldados — `decisoes/soldados.md`
- Rotas do editor viram soldados; engine diz quanto ele vê (raio da física); cérebro em Lua no jogo. Baixo.
- Caminhos: mapa de um quadrado da cidade (chão e peças), refeito pelo editor. Baixo.

## Jogador furtivo — `decisoes/furtividade.md`
- Teclas viram comandos; postura e pose escolhem a animação; visão com alvo baixo; regras em Lua. Baixo.

## Prédios, interiores e luz — `decisoes/predios.md`
- Gerador de prédios sobre kit modular com curvas; decalques; muitos interiores, pela história do morador; gera uma vez, o dono retoca. Alto.
- Luz pré-calculada em camadas, com ciclo de dia e noite contínuo. Alto.
- Engine para uma pessoa e para equipes: conteúdo por área, arquivos gerados fora do git. Médio.

## Nomes em inglês — `decisoes/nomes-em-ingles.md`
- Código, pastas, vocabulário Lua, conversa e nomes do jogo em inglês (dono, 07/12/2026); documentos, textos e scripts do dono em português. Médio.

## Ferramentas — `decisoes/ferramentas.md`
- CMake + MSVC/gcc; `compilar.bat` para o dono; bibliotecas em `third_party/`, as grandes por `tools/download.py`. Baixo.
- GitHub privado: testes Windows × Linux a cada envio (cota: `ferramentas.md`). Baixo.
- Métricas com limites; limite só sobe com justificativa escrita. Baixo.
- Engine em `engine/` com versões marcadas (`v0.1`); jogos a usam por submódulo. Médio.
- Protótipos ficam como prova executável (decisão do dono). Baixo.
- Faxina por evento (`docs/FAXINA.md`). Baixo.
