-- Fase do prototipo 2: uma pilha de caixas, bolas caindo por cima e uma bola que pula.
-- Vocabulario: semente(n), chao {}, caixa { ... }, esfera { ... }.
semente(42)
chao {}

-- Pilha de 5 andares, 3x3 caixas cada
for andar = 0, 4 do
  for i = -1, 1 do
    for k = -1, 1 do
      local claro = (andar + i + k) % 2 == 0  -- xadrez, para ver cada caixa
      caixa { nome = "caixa_" .. andar .. "_" .. i .. "_" .. k, x = i * 1.05, y = 0.5 + andar * 1.01, z = k * 1.05,
              cor = claro and { 0.85, 0.6, 0.35 } or { 0.6, 0.38, 0.2 } }
    end
  end
end

-- Bolas soltas em circulo acima da pilha (usa seno e cosseno proprios)
for n = 1, 12 do
  local a = n / 12 * 2 * math.pi
  esfera { nome = "bola_" .. n, raio = 0.3, x = math.cos(a) * 1.5, y = 8 + n * 0.5, z = math.sin(a) * 1.5 }
end

esfera { nome = "pulador", raio = 0.4, x = 5, y = 1, comportamento = "pulador", cor = { 0.9, 0.2, 0.2 } }

-- Controlado pelo jogador 1 (comandos "pular" e "mover <x> <z>")
esfera { nome = "heroi", raio = 0.4, x = -5, y = 0.4, comportamento = "controlado", cor = { 0.2, 0.4, 1 } }
