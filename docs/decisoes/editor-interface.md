# Editor UI standards

Owner, 09/12/2026; reworked 14/12/2026 (`v0.9.61`, his list). Every new tool follows this.

- **Icons first:** top bar = icons only, tooltip = short name + key. Words only where no symbol says it (sliders, kinds of road). Icon in use = yellow.
- **Panels by context, none open by default:** Colocar tool → Peças + Objetos (tabs, left). Chosen piece or brush/road/patrol tool → Propriedades (right, titled by what it shows). Objetos (other tools), Ajustes do jogo, Linha do tempo, Aparência dos modelos: own icon toggles. A side with nothing open takes no room. Rules in `editor_ui.cpp`.
- **Explanations hidden:** "?" on the bar = help of the tool in hand (+ Câmera, Atalhos closed); small "?" in a panel (`help_mark`). Never loose text in a panel. Last message: shown 3 s at the bottom; success that shows by itself says nothing.
- **Long panels = closed sections** (`"Jogador: tiro"` → Jogador > Tiro); yellow name = something inside changed by the owner. Objetos groups equal pieces, closed.
- **Names for someone who never saw the engine**, not from chat with the owner: Posição inicial (one button, click on ground; kept on restart and reopening; flag shows it; was "Jogador aqui"/"Início normal", `player_reset` only by conversation), Linha do tempo, Opções de teste, Aparência dos modelos, Rotatória, Rotação, padrão.
- **Owner's panels** (15/12/2026, `editor_ui_notebook.cpp`, `notebook.h`), files in `game/planning/`, only `next_steps.txt` in git (rest: OneDrive):
  - Próximos passos: `next_steps.txt`, Claude writes (Portuguese, simple): `#` section, `*` he tests, `-` to do, `>` now, `x` done, `?` he decides, other lines = detail; live reload. His answers (Deu certo, note) in `answers.txt`, found by the step's exact text: rewording a step loses its answer. Handled = remove the step.
  - Anotações: `notes.txt`, saved at each key. Ctrl+V with a picture copied = `images/N.png` + `[imagem N]` in the text (also in step notes). Copiar tudo = notes + answers + picture paths.
  - Ideias (owner 17/12/2026, lightbulb icon): `ideas.txt`, his undecided ideas so they are not forgotten. **Claude never reads it**; not in Copiar tudo nor Enviar. Pictures like Anotações.
  - Claude reads all (but ideas.txt), writes only `next_steps.txt` and `reply.txt`. Plan stays in `plano-bases.md`; update both together.
  - Enviar ao Claude: `send.txt` -> `tools/listen.py` (background task in Claude's chat) prints it and ends, which wakes the chat. `listening` touched every 5 s = "ouvindo". One listener at a time; start again at the end of each turn; `--reply "..."` shows under the button. Dies with the app: then the text waits. Pushes, deletions and the like still need his yes in chat.
  - `test_notebook.cpp` drives the real panels without a window; `edit paste` = Ctrl+V by conversation.
- **Texts changed by the owner (`v0.9.94`, his idea):** Ctrl+click on any text or icon of the panels = box to write another; outline with Ctrl held. `editor_ui_words.*`, kept in `game/planning/texts.txt` (`=` original, `>` his). Claude: `listen.py` says how many; move them into the code (tunables: the game's Lua), then empty the file. New panels: write texts through `ui::button`, `ui::text`, `icon_button`... or they cannot be changed. Not yet: hints inside fields, combo items, texts with numbers in the middle. By conversation: `edit word <text>`. Panel ids are `###Name` (`paineis-3.ini`, converts the old one).
- Bar: icons get closer when the window is narrower than it (`natural`).
- **Layout free per person:** ImGui docking; `%APPDATA%/CLAIEngine/editor/` (`paineis-2.ini`: file name changes when the panel set does; `layouts/`, `scale.txt`, `thumbs/`). Gear: default, saved layouts, size.
- **Colors (panel = world):** yellow chosen/active/changed, blue where it lands, green collision, orange road/brush, red delete.
- **Tools** (1–5): Selecionar, Colocar, Esculpir, Estradas, Patrulhas. F1 hides panels. Game HUD not drawn while editing.
- **Colocar** (`placing.cpp`, `ghost.cpp`): a click on a piece in Peças puts it in the hand; drawn at the mouse already in place (glow, no shadow); Q/E turn, Page Up/Down a floor; click places, stays in hand; Esc lets go. Lands on the piece under the mouse (physics ray; a wall's side = its foot), else on sidewalk/ground. Grid: always on the ground; on top of a piece only for kit parts with pivot on a corner, props (pivot centered, `Editor::centered`) go exactly where the mouse is. Dragging with Selecionar lands by the same rule. Pick = physics ray (was a ball around the box), small items from 15 cm beside.
- **Tab camera:** game camera closer than 10 m → 18 m, from above (`open_view`).
- **Unity shortcuts** when free: right button looks; WASD flies; right + Q/E down/up; Shift fast; wheel zoom. Click on the world drops the text field; keys never go to a field while the right button is held. Tab always toggles the editor, even in a field.
- **Ground around the editor camera** (`v0.9.27`): terrain drawn there too; physics only around the player.
- Closing the main window closes the game, loose panels or not.
- Lucide icons merged in the Atkinson Hyperlegible font (`editor_icons.h`, codes from Lucide's `codepoints.json`). Thumbnails: one per frame, visible pieces only, remade on model/scale/`THUMB_RULE` change. Pieces: groups by the word after `SM_`, Recentes, search.
- Arrows + ring: world axes, drawn over all; grid steps x/z, 25 cm height, 15° turn; one command on release.
- **Conversation** (`editor_show.cpp`, to see the UI in pictures): `edit tool pick|place|brush|road|patrol`, `edit hand <piece>`, `edit panel objects|tuning|time|models|help|steps|notes`, `edit point <x> <y> [click]` (0–1), `edit point off`, `edit focus`. A click changes the owner's map: `edit undo` after.
- Cost to reverse: low (only `editor_ui*`).
