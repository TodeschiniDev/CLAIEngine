# Follow camera vs walls (`v0.9.48`)

Owner 11/12/2026: camera went inside geometry. Measured with `camera` (now prints eye room: nearest hit along eye's right/left/up/down/ahead/behind within 1 m, "DENTRO" < 0.25 m, "ALGO ENTRE" if target->eye blocked; rays skip the followed body). Before: player 0.35 m from a 3 m wall, 5 of 8 yaws < 0.25 m, one fully inside.

Causes:
- Shoulder target inside the wall the character leans on: the pull-in ray started inside, saw nothing.
- One thin ray; the picture (near 0.25, ~0.27 half-width) is not a point.
- Tall wall right behind: no spot on the line; min distance 0.4 put the eye in it.

Fix (`app/camera_rig.cpp`):
- Shoulder: ray body middle -> shoulder (+ROOM 0.3), skipping own body; target kept ROOM off the wall.
- Pull-in: 5 rays target -> eye and eye ±ROOM along its right/up; closest wins; distance = hit - ROOM.
- Side push: rays from the eye ±ROOM right/up; a hit moves target+eye off it.
- Cramped (room behind < TIGHT 1.2 m): eye tilts up (same smoothed `over` as wall climb) to the first tilt with room >= min(zoom, 1.7); none: tilt with most room.
- Measured after: all 12 yaws >= 0.30 m by a wall and in a corridor; hips on screen in all; wall climb camera unchanged (4.5 m, hips on screen).
- Risk: rays per frame 1 + ~25 (tilt search only when cramped/posing). Fine for one camera.

## Height cap, MGS style (`v0.9.49`)
Owner 11/12/2026: high tilt let the camera see over a 3 m wall (stealth exploit). Asked how MGS does it; chose MGS (main reference): close behind the shoulder, never high; peeking will be a deliberate action later (corner/wall peek, not done).
- `camera{}` new numbers: `top` (max eye height over target, m), `tilt_up`/`tilt_down` (deg). Any camera{} number may name a tunable{} instead (`distance = "CAMERA_DISTANCE"`): owner edits in panel, live. `FollowCamera.tuned` field -> tunable.
- Eye height capped: distance = min(distance, top / sin(tilt)) (tilting up brings it closer). Wheel = factor 0.35..1.5 of the game distance.
- Very close (< 2 m): aim lowered up to 0.6 x height (chest), body stays in the picture.
- Fatia1 defaults: distance 3.5 (was 4.5), height 0.7, shoulder 0.6, top 1.0, tilt up 72, down 20 (group "Câmera").
- Measured (3 m wall, player 0.6 m away facing it): eye max 0.39 m below wall top at any tilt; hips on screen 15..85 deg; after landing back to the wall: eye 0.7 m, room >= 0.46, hips on screen. top 0.5 tested: too close already at 30 deg (hips off screen).
- Open: crouching does not lower the cap (target from body middle); eye can see over cover lower than ~2.6 m (accepted, as MGS/TLOU).
