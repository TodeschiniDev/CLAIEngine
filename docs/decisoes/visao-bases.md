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
- **Two ways to build (owner, 15/12/2026):**
  - Modular: searchlight towers, guard posts, fences, walls, patrol routes, soldiers, more. Placed piece by piece.
  - Ready-made buildings, strategy-game style: deployed whole, then upgraded by level. E.g. bathrooms, mess hall, dorm, hangar, airstrip, heliport, greenhouse, super-soldier lab, vehicle workshop.
  - Player starts with a small base; structure and defenses grow over time.
- **Resources come from the base itself (owner, 15/12/2026):** greenhouse -> food -> more soldiers; mining -> structures and weapons; genetic study stolen from another base -> better super-soldiers at the lab. Reason to develop and to protect.
- **Leaning, not decided (owner, 15/12/2026):** being invaded costs something real, up to a cap, then no more.
- **Claude's proposals, owner has not answered (15/12/2026):**
  - Loss = part of the stored resources only; never buildings or levels; a stolen study is copied; protected for a while after an invasion (else the weak get weaker).
  - Who invades offline? Nobody would load a file that makes him lose. Until a server: attacks made by the game.
  - Production counts by play (mission, game day), not the PC clock (trivially cheated, punishes absence).
  - Buildings enterable, loot inside the building that makes it.
  - First set small: 4 buildings x 2 levels. Every building x level is content to make.
- Lots, objectives, dev bases, test tools: `plano-bases.md`.
