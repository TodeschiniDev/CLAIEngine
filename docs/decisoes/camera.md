# Follow camera (`v0.9.51`, 13/12/2026)

## Through the character, never over it (`v0.9.73`, 15/12/2026, owner, MGSV video)
Owner: indoors and by walls the camera got in the way; it went up over the head. MGSV: angle stays the player's, eye comes in, character fades, eye passes through.
- Gone: tilting up for lack of room (`TIGHT`), aiming at the chest when close, shoulder shrinking when close. `view.tilt` = player's tilt always, except crossings (`camera_over`, pose).
- `View::solid`: 1 from 1.15 m between eye and body axis, 0 at 0.45 m. `DrawItem::ghost` / `SkinnedItem::ghost` mark the followed one and what it holds; `ghost_gpu.cpp`: depth first, then color blended by a constant (no grain, no insides). Shadow stays.
- `test_camera.cpp`: tilt never changes by itself (< 0.1 deg); on screen only required when the eye is > 1 m back. Largest jump 0.35 -> 0.25 m. Mix measured in `test_graphics.cpp`.
- Old rules below about < 1.2 m of room and < 2 m no longer hold.

Rewritten: rules had piled up (rays, side push, separate tilt search) and new sweep tests broke them (wall/corridor/corner: room 0.00 m, hips off screen in 1491 of 6480 frames, jumps 0.9 m/frame).
- `app/camera_rig.cpp`, one principle: the eye is a ball (ROOM 0.27 m, `PhysicsWorld::spherecast`) going head axis -> shoulder -> back; it stops at what it touches. Nothing else places the eye. Ball already touching (window frame while crossing): thin ray instead.
- Order in `update`: turn/tilt; head (rises with a pose) + which shoulder; tilt over what is in the way (pose, `camera_over` piece, < 1.2 m of room); sideways; back; aim.
- Shoulder: 5 places right -> left, first with 80% of the room (also looked at +-8 deg, so it moves before the wall comes in). Wall on the right = over the left shoulder, as MGS.
- In at once, out gently (6/s). Under 2 m: shoulder shrinks, aim goes down to the chest (eye does not move).
- Tests `test_camera.cpp` (headless; `CAMERA_NUMBERS=1` prints): open, wall 5 cm from the body, corridor 2 m, corner; 6 tilts x 360 deg. Rules: room >= 0.25, never over `top`, belly on screen, nothing between, <= 0.35 m per frame. Change the camera only with these passing.
- Measured in ProjetoFOB by a kit wall: 108 views, 0 bad, least room 0.27; climb: hips on screen throughout.
- Known: cuts in when the wall comes between (landing after a climb).
- Conversation: `camera` (eye room, hips on screen), `camera giro`, `camera inclina`.

## Height cap, MGS style (`v0.9.49`)
Owner 11/12/2026: high tilt let the camera see over a 3 m wall (stealth exploit). Asked how MGS does it; chose MGS (main reference): close behind the shoulder, never high; peeking will be a deliberate action later (corner/wall peek, not done).
- `camera{}` new numbers: `top` (max eye height over target, m), `tilt_up`/`tilt_down` (deg). Any camera{} number may name a tunable{} instead (`distance = "CAMERA_DISTANCE"`): owner edits in panel, live. `FollowCamera.tuned` field -> tunable.
- Eye height capped: distance = min(distance, top / sin(tilt)) (tilting up brings it closer). Wheel = factor 0.35..1.5 of the game distance.
- ProjetoFOB defaults: distance 3.5 (was 4.5), height 0.7, shoulder 0.6, top 1.0, tilt up 72, down 20 (group "Câmera").
- top 0.5 tested: too close already at 30 deg.
- Open: crouching does not lower the cap (target from body middle); eye can see over cover lower than ~2.6 m (accepted, as MGS/TLOU).

## Through the climbed wall (`v0.9.55`, 13/12/2026, owner approved)
Owner: after the climb the camera went over the player (disorienting), whole ride erratic, dizzy. Cause: wall between on the way down -> eye cut in at 35 m/s, tilt 11 -> 71 deg at 275 deg/s, stuck there until walking.
- Game value `camera_through` = wall piece (ProjetoFOB: climb only; other crossings keep `camera_over`). From the pose until nothing is between head and eye, the rig ignores that wall, the pieces in line (`Slab::bodies`) and walls meeting it at a corner (`corner()`, only once they come between): same angle and distance. Plain walls only (`slab_of`).
- `View::cut*` + `DrawItem::cut`: those pieces open in an ellipse around the character (1.7 x 1.6 m half sizes, grainy border, `discard` in scene.frag, shadow unchanged), only where they hide the body; widens to the whole view when the eye is < 1.6 m from the wall, so passing through it shows no wall.
- Height: spring (RIDE/FALL), capped at wall top + 0.2 m: no jerk, less way down.
- Measured same climb: eye 35 -> 6 m/s, tilt speed 275 -> 7 deg/s, distance always 3.5 m. Turning 360 deg at the wall after landing: no jump. Test "over a wall and away" in `test_camera.cpp`.
- Known: for ~0.1 s of the fall only head and shoulders on screen; standing against the wall the opening stays; going back in time to just after the landing starts with the old cut-in (the rig does not rewind).
- Dropped: land farther (needs 3.5 m), turn the camera sideways (loses direction).
