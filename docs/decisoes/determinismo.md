# Determinismo e física

Provado nos protótipos 1 e 2 (11/11/2026). Teste a cada envio: Windows (MSVC) e Linux (gcc) precisam dar a mesma impressão digital.

- Prova atual: 1200 passos de uma pilha de 45 caixas com 12 bolas caindo e uma bola que pula por sorteio; 90 mil resultados de funções matemáticas; replay gravado no Windows reproduzido no Linux. Tudo idêntico.
- gcc/clang com `-ffp-contract=off` (não fundir contas de ponto flutuante); MSVC não funde por padrão. Custo: baixo.
- Matemática própria em double (seno, cosseno, tangente, arcos, exp, log, potência), feita só de soma, multiplicação, divisão e raiz (exatas pelo IEEE). Erro menor que 1e-13 comparado à do sistema. Custo: médio.
- Furo achado: no protótipo 1, `math.sin` e `^` do Lua usavam a biblioteca do sistema (difere entre Windows e Linux). Corrigido no 2; o 1 fica como está.
- Jolt 5.6.0 em modo determinístico entre plataformas (ele mesmo desliga FMA). Uma única porta de entrada (`fisica.cpp`); o resto não vê o Jolt (regra verificada pelas métricas). Física em um núcleo só por enquanto. Custo: médio.
- Foto do mundo = estado do jogo + estado salvo do Jolt (`SaveState`). Restaurar e continuar dá resultado idêntico. 203 KB, salva em 0,3 a 1 ms. Custo: alto.
- Ainda não testado: criar e destruir objetos durante a partida (a foto do Jolt supõe os mesmos corpos); física em vários núcleos.
- Custo da física: 500 objetos, 0,6 ms por passo (1,36 ms no GitHub), de 16,7 ms disponíveis.
- Jolt exige processador com AVX2 (padrão dele; o Steam Deck tem). É uma opção de compilação. Custo: baixo.
