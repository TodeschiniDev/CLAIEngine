-- Prototype 5: an island of 2 x 2 km generated from a seed, in chunks of 64 m loaded around the player.
seed(5)
environment { sky = { 0.55, 0.7, 0.85 }, fog = { 0.6, 0.72, 0.82 }, fog_start = 90, fog_end = 290,
              ambient = 0.35, sun = 0.65 }
terrain { seed = 21, size = 2048, chunk = 64, height = 60, load_radius = 256, loads_per_step = 1,
          focus = "player", trees = 14, rocks = 6 }

-- The player: a 1.8 m capsule standing on the ground in the middle of the island
character { name = "player", x = 0, y = game.ground_height(0, 0) + 1.5, z = 0, height = 1.8, radius = 0.3,
            behavior = "player", archetype = "hero" }
camera { follow = "player", distance = 4.5, height = 0.7, shoulder = 0.6 }

-- Robot that plays (window with --robot, and the tests): crosses the island west to east, then back north
robot { object = "player", route = { { -700, 0 }, { 700, 0 }, { 700, 400 } } }

-- Final art (optional): put tree.glb / rock.glb in prototipos/p5-world/assets (or the folder in CLAI_ASSETS).
-- Without the files, trees and rocks stay as blockout (block + ball). The model pivot goes on the ground.
archetype { name = "tree", visual = "tree.glb", scale = 1 }
archetype { name = "rock", visual = "rock.glb", scale = 1 }

-- The player's final art (owner's assets, in prototipos/p5-world/assets/player and /weapons): Tripo model with
-- Mixamo clips (adapted by bone role), as tall as the capsule. Without the files the player stays a capsule. The clip follows the body: idle, walk, run, jump; the rifle goes in the hand.
archetype { name = "hero", visual = "player/player.fbx", texture = "player/player_albedo.jpg",
            animations = { idle = "player/idle.fbx", walk = "player/walk.fbx", run = "player/run.fbx",
                           jump = "player/jump.fbx",
                           -- with the rifle: upper body from the end of "raise" (rifle up), legs from the clips above
                           armed = { file = "player/raise.fbx", loop = false } },
            walk_speed = 1.4, run_speed = 5,
            -- Rifle held with both hands: grip in the right one, pointing to the left one. F / square puts it away.
            hold = { visual = "weapons/rifle.fbx", texture = "weapons/palette.png", bone = "RightHand", support = "LeftHand" } }
