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
