-- Comportamentos: funcoes sem estado proprio. Dados ficam nos componentes (C++).
local FORCA_DO_PULO <const> = 5
local CHANCE <const> = 0.02  -- por passo, quando no chao

comportamento("pulador", function(eu)
  if jogo.no_chao(eu) and jogo.sorteio() < CHANCE then
    jogo.impulso(eu, 0, FORCA_DO_PULO)
  end
end)
