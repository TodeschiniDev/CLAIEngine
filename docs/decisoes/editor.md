# Editor (ferramentas do dono e do Claude)

Decidido com o dono em 08/12/2026 ("Sim, como recomendou").

## Decisões do dono
- **Dentro da janela do jogo:** Tab liga e desliga o modo de edição; o que se vê é o próprio jogo. Só no PC de desenvolvimento (mouse e teclado); o jogo distribuído sai sem o editor. Custo: baixo.
- **Arquivo separado:** o editor escreve `game/placed.lua` (gerado, legível, uma linha por objeto), carregado depois do `level.lua`. O `level.lua` continua sendo escrito à mão (regras). Custo: baixo.
- **Primeiro pedaço:** colocar, mover, girar e apagar objetos; painel com os números do objeto escolhido (deslizantes); desfazer e salvar. Terreno, caminhos de inimigos e o resto depois. Custo: baixo.

## Decisões técnicas
- **Tudo é comando de texto** (`place`, `move`, `turn`, `delete`, `adjust`): o painel, o mouse e a conversa do Claude mandam os mesmos comandos. Cada comando guarda o seu contrário: desfazer e refazer sem limite. Custo: médio.
- **`place { archetype, x, y, z, yaw, size }`**: objeto parado (caixa na física, modelo do arquétipo no desenho). **`adjust { archetype, field = valor }`**: muda números de um arquétipo que são só de apresentação (ex.: a pegada do rifle), vistos na hora, sem recomeçar a partida. Mudanças em objetos valem no mundo rodando, sem recomeçar (desde v0.9.3); só desfazer um ajuste de arquétipo relê a fase.
- **Como ficou (v0.9.3, 09/12/2026):** `src/editor/`: `edits.cpp` (comandos, desfazer, escreve o `placed.lua`), `editor.cpp` (câmera que voa, escolher pelo raio do mouse, arrastar, clique coloca, Ctrl+D), `editor_ui.cpp` (painel), `editor_panel.cpp` (ImGui por uma camada `FrameLayer` do Video). Objetos mudam no mundo rodando (`apply_placements`), sem recomeçar; caixa de 3 lados do tamanho do modelo (pivô tomado como centro da planta). Ajuste de arquétipo vale na hora (comando ao soltar o deslizante). Conversa: `edit on|off`, `edit <comando>`. `GameConfig.editor = false` no jogo distribuído.
- **Painéis:** Dear ImGui 1.93.0 (MIT), baixado pelo `tools/download.py`; só os arquivos do editor o veem (regra nas métricas).

## Terreno com marcas (pincel feito na v0.9.7; rodovia e base de prédio a fazer)
Conversado com o dono em 09/12/2026 ("registre"). Não implementado.
- **Terreno = regras + marcas.** A altura de cada ponto vem das regras (semente) e depois das marcas desenhadas no editor, em ordem, salvas como o `placed.lua`. Desenho e física usam a mesma conta (determinístico). Mudar uma marca refaz só os pedaços que ela toca, sem recomeçar a partida.
- **Rodovia:** pontos clicados no chão viram uma curva suave com largura. Na seção transversal o terreno é aplainado (corta morro, aterra vale, bordas em barranco até o chão natural). No comprimento a estrada **sobe e desce o morro**: segue o terreno com a subida suavizada e um limite de inclinação (ex.: 8 %); onde o morro é mais íngreme que o limite, a estrada corta mais fundo ou aterra mais alto, e o editor avisa (a saída natural é fazer a estrada em curvas, serpentina). A pista é uma malha própria (lisa); árvores e pedras na faixa somem. Trecho marcado como ponte não mexe no terreno: vira peça por cima.
- **Edifício:** objeto colocado como os outros, com uma **marca de base** (retângulo plano do tamanho da planta, rampas suaves até o terreno) que anda e gira com ele; árvores dentro da base somem; colisão do próprio modelo quando houver (entrar no prédio), senão caixa.
- **Limites:** túnel e caverna não cabem numa grade de alturas (só com peça especial, se o jogo pedir); ~1 ponto de altura por metro: borda do barranco serrilhada de perto, pista e prédio lisos.
- **Relevo: misto (decisão do dono, 09/12/2026).** As regras geram a base e o dono edita como quiser. Consequências: o **pincel de terreno** (levantar, abaixar, suavizar, aplainar) é ferramenta principal, não detalhe. As pinceladas ficam guardadas como uma **camada de ajuste** (grade de diferenças de altura por pedaço, somada às regras), não como lista de marcas: milhares de pinceladas numa lista ficariam lentas de recalcular. Rodovia e base de prédio continuam marcas (se movem e se refazem). Custo de voltar atrás: médio.
- **Pincel (v0.9.7):** levantar, abaixar, suavizar, aplainar; diferenças em centímetros nos pontos dos pedaços, um arquivo por pedaço em `game/terrain/` (equipe: áreas diferentes, arquivos diferentes); uma pincelada desfaz de uma vez. `terrain{ flat_radius }`: meio plano, sem árvores (cidade).
- **Regras congeladas depois de editar:** a camada guarda diferenças sobre a base; mudar a semente ou os números das regras depois de esculpir muda o chão por baixo e estraga o que foi feito naquela área. Ao começar o mapa de verdade, escolher as regras e não mexer mais (o editor avisa se mudarem com edições salvas).

## Planejado: editar por área, jogar completo
Ideia do dono, 09/12/2026. Não implementado; vale quando o mapa crescer.
- Editando, os pedaços do mundo seguem a câmera do editor (só a área em uso), com o mundo vivo parado.
- Botão de jogar: "daqui" (personagem onde está a câmera) ou "do começo".
