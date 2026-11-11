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
