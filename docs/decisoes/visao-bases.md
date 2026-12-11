# Game vision: stealth + player bases (owner, 11/12/2026)

Stealth game like MGSV forward bases (FOB), no PvP at first (door open).

- **Loop:** player reaches resource tiers; each tier lets him build a bigger base (more/better soldiers, equipment, weapons, tech). Building ≈ engine editor with limits.
- **Base = build data.** Invading = the invader's game builds the base from a file. Fits engine: level is already text (`placed.lua`, patrols) and deterministic (base owner can watch the invasion as a replay).
- **Accepted (owner):**
  - No network first: whole loop offline; another's base arrives as a file (traded by hand). Later a server only stores files.
  - Traded base = data-only format, never Lua (loading someone's Lua = running their code).
  - Validate rules on load (budget, limits): files can be hand-edited.
  - Builder made for the player from the start, simplified gradually by use.
- **Cheating:** encryption only delays (key ships in the game). Real: validate on load (now); server validates and signs (later). No crypto effort until then.
- **Soldier grades** (owner, 11/12/2026): grades C/B/A with better stats (e.g. top speed C 2.5, A 3.5 m/s). Today's tuning knobs are the base for the stats.
- **OPEN (owner):** how resources are earned; what the invaded owner gains/loses. Ideas: Mario Maker style (a good base is the goal), or gain when the invader fails instead of losing when invaded.
- Lots, objectives, dev bases, test tools: `plano-bases.md`.
