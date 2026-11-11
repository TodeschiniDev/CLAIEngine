-- Comportamentos: funcoes sem estado proprio. Dados ficam nos componentes (C++).
local FORCA_DO_PULO <const> = 5
local CHANCE <const> = 0.02  -- por passo, quando no chao

comportamento("pulador", function(eu)
  if jogo.no_chao(eu) and jogo.sorteio() < CHANCE then
    -- direcao sorteada: exercita seno, cosseno e potencia proprios
    local angulo = jogo.sorteio() * 2 * math.pi
    local lateral = 2 ^ 0.75
    jogo.impulso(eu, math.cos(angulo) * lateral, FORCA_DO_PULO, math.sin(angulo) * lateral)
  end
end)

local VELOCIDADE <const> = 3

comportamento("controlado", function(eu)
  local c = jogo.comando(1)
  if c == nil then return end
  if c == "pular" then
    if jogo.no_chao(eu) then
      jogo.impulso(eu, 0, 6, 0)
      jogo.registrar(jogo.nome(eu) .. " pulou")
    else
      jogo.registrar(jogo.nome(eu) .. " tentou pular no ar")
    end
    return
  end
  local x, z = string.match(c, "^mover (%S+) (%S+)$")
  x, z = tonumber(x), tonumber(z)
  if x and z then
    jogo.impulso(eu, x * VELOCIDADE, 0, z * VELOCIDADE)
    jogo.registrar(jogo.nome(eu) .. " moveu " .. c:sub(7))
  else
    jogo.registrar("comando desconhecido para o heroi: '" .. c .. "' (use 'pular' ou 'mover <x> <z>')")
  end
end)
