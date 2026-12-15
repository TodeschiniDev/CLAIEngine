# First game: Faroleiros

Owner chose 11/11/2026 from four ideas. Pulled engine pieces in the right order (engine gets what a game needs). Four milestones delivered 12/11/2026, engine v0.5. Steps in git; current truth here.

## Game (owner)
- Two lighthouse keepers on an islet for one night. Shadows rise from the sea and walk to put out the light. Players carry oil barrels to keep it lit and scare shadows with lanterns. Dawn ends it.
- Tone melancholic: dark sea, fog, near silence (owner: very low sounds). Tense, no jump scares.
- Simple dark shapes; lighthouse and lantern light make the mood. Art and sound script-generated.
- Two on one screen (keyboard + pad) or solo (owner). Steam network deferred (engine single player).
- Oil at zero: 0.5 s to pour a barrel before losing — "win at the last instant", like coyote time.
- Owner found it easy at milestone 3; tunes difficulty himself in `game/tuning.lua`.

## Organization (Med)
- Own repo (`TodeschiniDev/Faroleiros`, private), engine as submodule pinned to a tag; updating is deliberate. Game CI reads the engine with a read-only key (owner authorized).
- Numbers in `game/tuning.lua` (owner's); tests use fixed `testes/tuning.lua`.

## Current rules (`game/behaviors.lua`, numbers in tuning)
- 10 min night with bar; sky lightens in the last minute; dawn = win.
- Lamp oil: drains alone, each arriving shadow drinks, barrel poured near lighthouse refills; empty barrel returns to depot, refills slowly. No oil: beam and lamp fade out.
- Shadows: spawn at sea in growing waves, lull mid-night; follow path map to lighthouse, avoid crates and barrels.
- Lantern: lit ball beside the keeper + sharp-edged ground disk exactly the scare zone (owner: rule made no sense without it). Inside, shadow flees and gains fear; too much = dissolves. Outside, fear fades 4× slower.
- Beam stuns (owner): shadow stops while lit + `BEAM_STUN` s; no oil = no stun. Doesn't dissolve (lantern stays needed).
- Beam tilt/width in tuning to reach near the islet. Round cone: wider near = wider sideways; thin tall beam needs a small engine shader change.
- Start menu (Solo / Two keepers), pause, end; pt and en texts. Solo: smaller, sparser waves; yellow keeper takes keyboard and pad.

## Out / later
- "Push crates to block paths" (original idea): not in. Shadows go around; true blocking needs a live path map (`navegacao.md`).
- Owner, no rush: fog with visible beam in the air (now only where it hits).
- Next (owner 07/12/2026): second game, 3rd-person open world; `COBERTURA.md` phase 2. Faroleiros stays as is.
