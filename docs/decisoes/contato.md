# Limbs out of the piece (`v0.9.54`, 13/12/2026, wall climb; every crossing since `v0.9.63`, 14/12/2026)

Owner: head, hands and feet go into the wall while climbing; agreed to try an automatic correction on the climb only, with an on/off switch. Manual correction (drag a limb on a frame) = possible second step.
- `graphics/contact.*`, picture only, computed from the pose of the moment (no memory: rewind shows the same). Game sets value `keep_out` = piece name during the pose; ProjetoFOB: every crossing.
- `slab_of`: plain wall = one collision box; pieces in line with it count as the same wall. `piece_of` (`v0.9.63`): any piece with boxes + neighbours in line, as `Block`s; glass (< 6 cm) ignored; ways out = near, far, up, down, left, right through touching boxes, never down through the ground.
- `keep_out`: 1 whole drawn body moves by what trunk/thighs/shins need; 2 each hand, foot, head by its own need (arm/leg two-bone IK, back leans for the head), two passes. Way out = shortest of near face/top/far face, blended so it does not flip at the edge; never through the wall (side of the hips decides). Each push <= 15 cm (MOST_PUSH).
- Need is measured on the skin (about 400 vertices per part), not on joints.
- Conversation `inside <name> <piece>`: cm inside per body part (all vertices). Switch `RAW_POSES` (ProjetoFOB F8): clip as it is.
- Measured, kit wall 2.99 m, jump from against it: before up to 20 cm (foot), 19 hand, 11 shin, 11 trunk; after < 1 cm, trunk 3.7 cm in 2 of 52 samples. Limb offset changes <= 9 cm in 2 steps (clip itself moves up to 49). Cost 0.06-0.23 ms, only while crossing.
- Game: crossing settles in 0.15 s (was 0.25): at the start the body was too close and everything was inside.
- Windows, measured in game: hands/feet/shin up to 7.5 cm inside -> < 1 cm. Barrier: clean as the clip is.
- Open: standing still by a wall with the rifle still goes in; hands are not yet pinned to the top; elbows and knees only by moving the body.
- Obstacle families (owner agreed in principle, ranges to come from tests): low barrier, window, tall wall; later climb onto, drop/hang. Looks vary freely, shape does not; a new family only if it changes play.
- Tall wall range measured (13/12/2026; owner liked the climb): 2.4 to 3.3 m = same quality (hands grab at the top, < 5 cm inside). 2.0 m: hands 30 cm in the air; 1.6 m: 75 cm. Over 3.3 m the game refuses (its "building" ray at 3.3 m). Between 1.2 and 2.4 m = no family: not crossable (owner, 13/12/2026; `try_cross` refuses under 2.35 m, checked at 2.0 / 2.3 / 2.4).
