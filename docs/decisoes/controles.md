# Controls: mouse and pad apart (14/12/2026, `v0.9.65`)

Owner: one aiming sensitivity for both, dead zone too big (it was 34%, and the camera jumped from 0 to 34%).

- `controls{ mouse = { turn, tilt, aim }, pad = { turn, tilt, aim, dead, dead_camera, curve } }`: numbers or tunables. Mouse: times the normal; pad: deg/s at full push; aim: part while aiming (without it, `camera{ aim_turn }`).
- `input.cpp` gives raw sticks (`pad_left`, `pad_right`); `app/steering.cpp` applies round dead zone, rescaled from 0 (no jump), full at 96%, curve on the camera stick only.
- Defaults: dead 0.10, curve 1 (ProjetoFOB: 1.5), ProjetoFOB aim 0.34 both (the owner's number for the shared one; `CAMERA_AIM_TURN` gone, an orphan line in his tuning.lua is harmless).
- F3 shows how far each stick is now: at rest it tells the dead zone needed.
- Panel groups "Mouse" and "Controle". Open: settings screen in the pause menu for players, key remapping, invert Y.
