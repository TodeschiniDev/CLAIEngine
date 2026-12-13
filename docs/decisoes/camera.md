# Follow camera (`v0.9.51`, 13/12/2026)

Rewritten: rules had piled up (rays, side push, separate tilt search) and new sweep tests broke them (wall/corridor/corner: room 0.00 m, hips off screen in 1491 of 6480 frames, jumps 0.9 m/frame).
- `app/camera_rig.cpp`, one principle: the eye is a ball (ROOM 0.27 m, `PhysicsWorld::spherecast`) going head axis -> shoulder -> back; it stops at what it touches. Nothing else places the eye. Ball already touching (window frame while crossing): thin ray instead.
- Order in `update`: turn/tilt; head (rises with a pose) + which shoulder; tilt over what is in the way (pose, `camera_over` piece, < 1.2 m of room); sideways; back; aim.
- Shoulder: 5 places right -> left, first with 80% of the room (also looked at +-8 deg, so it moves before the wall comes in). Wall on the right = over the left shoulder, as MGS.
- In at once, out gently (6/s). Under 2 m: shoulder shrinks, aim goes down to the chest (eye does not move).
- Tests `test_camera.cpp` (headless; `CAMERA_NUMBERS=1` prints): open, wall 5 cm from the body, corridor 2 m, corner; 6 tilts x 360 deg. Rules: room >= 0.25, never over `top`, belly on screen, nothing between, <= 0.35 m per frame. Change the camera only with these passing.
- Measured in Fatia1 by a kit wall: 108 views, 0 bad, least room 0.27; climb: hips on screen throughout.
- Known: back flat against a wall looking out = near top-down (no room behind); cuts in when the wall comes between (landing after a climb).
- Conversation: `camera` (eye room, hips on screen), `camera giro`, `camera inclina`.

## Height cap, MGS style (`v0.9.49`)
Owner 11/12/2026: high tilt let the camera see over a 3 m wall (stealth exploit). Asked how MGS does it; chose MGS (main reference): close behind the shoulder, never high; peeking will be a deliberate action later (corner/wall peek, not done).
- `camera{}` new numbers: `top` (max eye height over target, m), `tilt_up`/`tilt_down` (deg). Any camera{} number may name a tunable{} instead (`distance = "CAMERA_DISTANCE"`): owner edits in panel, live. `FollowCamera.tuned` field -> tunable.
- Eye height capped: distance = min(distance, top / sin(tilt)) (tilting up brings it closer). Wheel = factor 0.35..1.5 of the game distance.
- Fatia1 defaults: distance 3.5 (was 4.5), height 0.7, shoulder 0.6, top 1.0, tilt up 72, down 20 (group "Câmera").
- top 0.5 tested: too close already at 30 deg.
- Open: crouching does not lower the cap (target from body middle); eye can see over cover lower than ~2.6 m (accepted, as MGS/TLOU).

## Open: camera on the wall climb (owner 13/12/2026: erratic, dizzy; lands under a top-down view)
Traced: follows calmly at 3.5 m until the body goes down the far side (0.9 s); then the wall comes between: eye cuts in at 35 m/s, tilt 11 -> 71 deg at up to 275 deg/s, stays 71 deg at 1.3 m until the player walks, ~2 s more to get back. Proposed (waiting for the owner): while the crossed piece (`camera_over`) is the only thing between, the eye ignores it, keeps angle and distance, and the piece is drawn see-through near the character; vertical ride softened.
