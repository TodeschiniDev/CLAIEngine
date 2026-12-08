-- Prototype 5 behaviors. 60 steps = 1 second.
local WALK <const> = 6     -- meters per second
local JUMP <const> = 5.5

-- Player: obeys player 1 (keyboard) or 2 (gamepad). Commands: "move <x> <z>" (relative to the camera) and "jump".
behavior("player", function(self)
  local c = game.command(1) or game.command(2)
  if c == nil then return end
  if c == "jump" then
    if game.on_ground(self) then game.impulse(self, 0, JUMP, 0) end
    return
  end
  local x, z = string.match(c, "^move (%S+) (%S+)$")
  x, z = tonumber(x), tonumber(z)
  if x and z then
    local vx, _, vz = game.velocity(self)
    game.impulse(self, x * WALK - vx, 0, z * WALK - vz)
  end
end)
