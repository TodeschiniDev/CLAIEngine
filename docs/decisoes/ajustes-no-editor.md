# Game numbers in the editor (11/12/2026, `v0.9.36`)

Owner asked: change the numbers that give the game its feel himself, organized.

- **The game declares** each with `tunable { group, name, value, min, max, text }` (ProjetoFOB: top of `behaviors.lua`; groups "Jogador: movimento" = section > subsection). Behavior reads `game.tuning("NAME")` every step: applies at once.
- **Panel Ajustes do jogo** (icon on the bar): closed sections, one slider each; yellow = changed by the owner, button back to default, one to reset all (asks first), search. Conversation: `edit tune NAME value`, `edit tune_reset NAME`, `edit tune_reset_all`.
- **Ctrl+click on a character** (any tool since `v0.9.62`; hits the drawn body, hips joint, not the capsule: in a climb they are far apart and the click took the wall; with the time line on a pose frame the window shows that pose's numbers too): window with what it does now (text value `status`, written by the game) and its numbers (`tunable{ behavior = ... }`); on a patrol point: its wait. Same for all soldiers (owner's choice). Conversation: `edit inspect NAME [point]`.
- **Owner's changes** go to `game/tuning.lua` (his, outside git; part of the level fingerprint), only what differs; names the game doesn't declare are kept.
- **Game tests** call `reset_tuning`: the owner's numbers never break them.
- Animation numbers (`pose`) show only with the time line stopped on a frame of it. Model looks (clip speed, held item): panel Aparência dos modelos.
- Cost to reverse: low.
