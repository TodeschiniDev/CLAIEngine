# Combat: the soldiers (stages 2 and 3)

The rest: `combate.md`.

## Stage 2 (13/12/2026)
- `game/fight.lua` (ProjetoFOB). Alert + sees the player within 25 m: stands, aims, 0.9 s, bursts of 3, pause ~1.1 s, comes up to KEEP_AWAY between bursts. Losing sight resets the reaction time. Holds fire with a comrade or a wall between; its bullets do not hurt comrades. No ammo count for soldiers.
- Same `fire()`/`bullet()` as the player. Spread 2.5 deg, x1.5 first burst, x1.6 player running. Crouched: nothing over CROUCH_STATURE x 1.8 m is hit (capsule stays tall), so low cover protects.
- Player 100 health, 10 a hit, back 15/s after 5 s without hits. Dead: falls (after a crossing, if in one), soldiers stand guard, 3 s, `game.finish("you_died")`, menu restarts.
- Engine `hurt{}`: red edges + arc on the side of the shooter (`build_overlay` takes the View).
- Time to die, `tests.exe --fight` (rerun after tuning): 3 soldiers standing 8 m 2.5 s, 15 m 3.8 s, 24 m 7 s; 1 soldier 5.5 / 7 / 11.5 s; running or crouched about x1.5.
- Switch NO_DEATH ("Você não perde vida").

## Stage 3 (14/12/2026)
- `game/tactics.lua` + `game/legs.lua` (walk, stand) in ProjetoFOB. No cover points in the editor: 31 rays fan out from the player toward the soldier, the far side of what they hit is the candidate. Works in any map or player base.
- Low piece (clear at 1.4 m): kneels, stands to shoot. Tall: needs a corner within 1.3 m, steps out. Cycle: hide ~1.5 s, out, 0.9 s aiming, 2 bursts, hide. Player goes around it: leaves it. Shot while out: hides. Shot while hidden: other place.
- Whoever sees the player tells alert soldiers within CALL. 6 s with nobody seeing: they come to look.
- Flank: a third of the alert team (FLANK_PART) goes 80 deg around at 13 m, others hold. Side = shorter way, 15 m penalty if a comrade took it. Same soldier again after 25 s. Then fights from there 8 s before looking for cover.
- Kneeling soldier is hit up to 1.15 m (as drawn; head bone measured 0.99). Behind a 0.7 m barrier the head shows: on purpose, the player's chance.
- Time to die standing still, soldiers with cover (`tests.exe --fight`): 3 at 8/15/24 m 4.3 / 10 / 13.5 s; 1: 8 / 19 / 35+ s.
- Path map had the 1 m doors closed (card room's soldier never got out): radius 0.3, cell 0.15. Costs ~0.5 s to make, so the engine remakes it once, on closing the editor (match stands still in it), not per piece.
- Open: no covering fire at the last place seen; all in cover may shoot at once.
