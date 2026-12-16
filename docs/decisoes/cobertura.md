# Player cover — v0.9.70 (owner 15/12/2026: key Q, drop Q/E camera turn)

- Engine: Q (pad Y/north) pressed -> one-step command `cover`. Q/E no longer turn the follow camera (`steering.cpp`); editor and non-follow views keep Q/E.
- Engine: value `hold_facing` = 1 -> body keeps `facing` while moving + sideways clips (as aiming, no gun raise) (`puppets.cpp`).
- Engine: values `camera_peek_x/_z` (world m) move the follow camera's head, smoothed (dt*6), clamped by a ball cast (`camera_rig.cpp`).
- Game `cover.lua`: feel wall along dir_x/z at body-middle -0.35 m within WALL_REACH; normal from 2 side feelers; low = nothing at +0.55 m -> crouch (restored on leave). Glued at 0.4 m by velocity each step; move projected on the wall (WALL_SPEED); end = side feeler 0.3 m misses -> stop + peek WALL_PEEK. Leave: Q, move away (dot > 0.7), jump (low: crossing over it), crossing, death.
- Aim in cover: state 2, anchor kept; at an end leans WALL_LEAN out, in the middle of a low one stands up; back to anchor on release.
- Knobs WALL_* (COVER_* taken by soldier tactics). Tests `ProjetoFOB/tests/test_cover.cpp`.
- Jump in cover (`v0.9.79`, owner): "low" was only measured on entering, so sliding to a window did nothing. Now jump always tries what is ahead; a window up to 1 m to the side counts (`window_beside`); a plain wall is not climbed, only let go.
- Not done: back-to-wall pose (uses idle facing out; modeler request if owner dislikes), cover-to-cover moves, blind fire.
