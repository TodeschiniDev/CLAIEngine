# Editor (ferramentas do dono e do Claude)

Decidido com o dono em 08/12/2026 ("Sim, como recomendou").

## Decisões do dono
- **Dentro da janela do jogo:** Tab liga e desliga o modo de edição; o que se vê é o próprio jogo. Só no PC de desenvolvimento (mouse e teclado); o jogo distribuído sai sem o editor. Custo: baixo.
- **Arquivo separado:** o editor escreve `game/placed.lua` (gerado, legível, uma linha por objeto), carregado depois do `level.lua`. O `level.lua` continua sendo escrito à mão (regras). Custo: baixo.
- **Primeiro pedaço:** colocar, mover, girar e apagar objetos; painel com os números do objeto escolhido (deslizantes); desfazer e salvar. Terreno, caminhos de inimigos e o resto depois. Custo: baixo.

## Decisões técnicas
- **Tudo é comando de texto** (`place`, `move`, `turn`, `delete`, `adjust`): o painel, o mouse e a conversa do Claude mandam os mesmos comandos. Cada comando guarda o seu contrário: desfazer e refazer sem limite. `src/editor/edits.cpp` não vê tela nem SDL e é testado sem janela. Custo: médio.
- **`place { archetype, x, y, z, yaw, size }`**: objeto parado (caixa na física, modelo do arquétipo no desenho). **`adjust { archetype, field = valor }`**: muda números de um arquétipo que são só de apresentação (ex.: a pegada do rifle), vistos na hora, sem recomeçar a partida. Mudanças em objetos recomeçam a partida (como ao salvar a fase).
- **Como ficou (v0.9.0, 08/12/2026):** `src/editor/edits.cpp` (comandos, desfazer, escrever o `placed.lua`), `editor.cpp` (câmera livre, escolher pelo raio do mouse, arrastar no chão), `editor_ui.cpp` (painel), `editor_panel.cpp` (ImGui sobre o quadro, por uma camada `FrameLayer` do Video). `place{}` cria um objeto parado com giro na física (`Object.yaw`). Mudar objeto escreve o arquivo e recomeça a partida; ajuste de arquétipo vale na hora (os deslizantes mostram enquanto arrasta; o comando, com desfazer, vai ao soltar). Conversa: `edit on|off` e `edit <comando>`. `GameConfig.editor = false` tira o editor do jogo distribuído. v0.9.1: Espaço/Shift sobem e descem a câmera; v0.9.2: câmera que voa (botão direito mira, W vai para onde mira, nunca entra no chão); recomeçar com o mesmo terreno mantém os pedaços já desenhados (antes o cenário piscava a cada mudança).
- **Painéis:** Dear ImGui 1.93.0 (MIT), baixado pelo `tools/download.py`; só os arquivos do editor o veem (regra nas métricas).
