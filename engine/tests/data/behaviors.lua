-- Comportamentos: funcoes sem estado proprio. Dados ficam nos componentes (C++).
local FORCA_DO_PULO <const> = 5
local CHANCE <const> = 0.02  -- por passo, quando no chao

behavior("pulador", function(eu)
  if game.on_ground(eu) and game.random() < CHANCE then
    -- direcao sorteada: exercita seno, cosseno e potencia proprios
    local angulo = game.random() * 2 * math.pi
    local lateral = 2 ^ 0.75
    game.impulse(eu, math.cos(angulo) * lateral, FORCA_DO_PULO, math.sin(angulo) * lateral)
  end
end)

local VELOCIDADE <const> = 3

behavior("controlado", function(eu)
  local c = game.command(1)
  if c == nil then return end
  if c == "jump" then
    if game.on_ground(eu) then
      game.impulse(eu, 0, 6, 0)
      game.log(game.name(eu) .. " pulou")
    else
      game.log(game.name(eu) .. " tentou pular no ar")
    end
    return
  end
  local x, z = string.match(c, "^move (%S+) (%S+)$")
  x, z = tonumber(x), tonumber(z)
  if x and z then
    -- velocidade alvo (nao acumula se a tecla ficar apertada)
    local vx, _, vz = game.velocity(eu)
    game.impulse(eu, x * VELOCIDADE - vx, 0, z * VELOCIDADE - vz)
  else
    game.log("comando desconhecido para o heroi: '" .. c .. "' (use 'pular' ou 'mover <x> <z>')")
  end
end)
