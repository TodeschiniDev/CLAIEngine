# Lua trancado e fronteira C++/Lua

Provado nos protótipos 1 (11/11/2026) e 2 (11/11/2026).

- Lua 5.4.9 compilado como C++: erro no script vira exceção e não pula a limpeza de memória do C++. Custo: baixo.
- Semente do hash de textos fixa em zero (`lua_ajuste.h`): sem ela a ordem interna (e a do `pairs`) muda a cada execução. Mesmo assim, nunca depender da ordem do `pairs`. Custo: baixo.
- Fora do Lua: os, io, package/require, debug, load, dofile, loadfile, print, rawset, collectgarbage, math.random/randomseed e corrotinas (corrotina guarda estado que não dá para copiar). Custo: médio.
- `math.sin/cos/tan/asin/acos/atan/exp/log` e o operador `^` usam a matemática própria (ver `determinismo.md`). Custo: médio.
- Global nova dá erro; as tabelas `jogo`, `math`, `string`, `table`, `utf8` e `_G` ficam trancadas contra chaves novas e contra trocar a metatabela. Furo conhecido: dá para sobrescrever uma função que já existe (ex.: `math.floor`); rever antes de liberar mods. Custo: médio.
- Comportamento sem estado verificado ao carregar: só pode usar de fora `_ENV` e funções que também obedecem; constantes com `local X <const> = ...` (não viram variável externa). Erros dizem o que fazer. Custo: médio.
- Fronteira: o Lua recebe o objeto como número (`eu`); funções `jogo.posicao/velocidade/impulso/posicionar/no_chao/nome/sorteio/comando/registrar/criar/destruir/achar/passo`; comportamentos por nome com `comportamento("nome", function(eu) ... end)`. Custo: médio.
- Vocabulário da fase: `semente(n)`, `chao {}`, `caixa { nome, x, y, z, tamanho, comportamento, parado }`, `esfera { ..., raio }`. Erros com exemplo do jeito certo. Custo: baixo.
- Custo medido: 500 objetos com comportamento, 0,13 ms por passo (0,28 ms nas máquinas do GitHub).
