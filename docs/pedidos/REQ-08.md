# REQ-08: o vale em volta e o pátio
Estado: aceito

Para quê: pinheiros e pedras hoje são blocos e bolas, e o pátio da base tem caixas no lugar de contêineres. São as peças que mais se repetem na tela. O jogador observa a base escondido entre elas. Faça depois do REQ-05; pode vir antes do 06 e do 07 se for mais rápido. Leia antes `docs/ART_GUIDE.md`.

## Regras deste pedido
- Pasta no jogo: `nature/` (itens 1 a 5, nomes `SM_Nature_...`) e `base/` (itens 6 a 9, nomes `SM_Base_...`).
- Pivô no meio da base. Árvores e pedras **descem 0,4 m abaixo do chão**, para não flutuar em terreno inclinado.
- **São centenas na tela**: o limite de triângulos aqui é para valer.
- Sem transparência: copa de árvore feita de volumes facetados, e não de folhas recortadas.

## Itens
1. `SM_Nature_Pine_A`, `_B`, `_C`: pinheiro de vale frio, 9 m, 7 m e 5 m. Tronco aparente até 1,60 m (dá para se esconder atrás: 0,40 m de grossura) e copa em camadas. Até 350 triângulos cada.
2. `SM_Nature_Pine_Dead`: pinheiro seco, só tronco e galhos grossos, 6 m. Até 250.
3. `SM_Nature_Rock_A` (3,00 × 1,10 × 2,00 m, esconde agachado), `_B` (2,50 × 2,20 × 2,00 m, esconde em pé), `_C` (0,80 m). Lados quase retos. Até 250 cada.
4. `SM_Nature_Bush`: moita densa, 1,60 × 0,90 × 1,20 m. Até 300.
5. `SM_Nature_Log`: tronco caído, 3,00 × 0,70 m. Até 150.
6. `SM_Base_Container`: contêiner de carga, **6,00 × 2,60 × 2,40 m**, fechado, comprido em X. Até 400. E `SM_Base_Container_Open`: o mesmo, oco, com as portas de uma ponta abertas; dá para entrar. Até 600.
7. `SM_Base_Tent`: barraca militar, 6,00 × 2,80 × 4,00 m, lona grossa, abertura de 1,40 × 2,10 m nas duas pontas, vazia por dentro. Até 600.
8. `SM_Base_Barrels`: três tambores juntos, 0,90 m de altura, 1,20 m de largura. Até 400.
9. `SM_Base_Camo_Net`: rede de camuflagem sobre quatro postes, 5,00 × 2,60 × 5,00 m, como um pano cheio, sem buracos. Até 400.

## Estilo
Vale frio: verdes escuros e apagados, pedra cinza, um pouco de musgo. Cores das três árvores parecidas, mas não iguais. No máximo 5 texturas no total, 1024 × 1024 ou menos, com `_N` e `_R`, CC0.

## Pronto quando
- Vitrine sem erro e medidas com até 5% de diferença.
- Dez pinheiros juntos na foto de 50 m não piscam nem parecem todos iguais.

## Perguntas

## Entrega
14 peças em `inbox/REQ-08/`. Programas: `tools/models/req08_nature.py` e `tools/textures/nature_textures.py`.

- **Conferido:** vitrine abre todas; medidas e triângulos dentro do pedido; nenhuma sobreposição de faces à vista. Juntei dez pinheiros (A, B e C girados) com pedras, moita e tronco numa cena: na foto de 50 m se separam bem e não parecem cópias. Foto parada não mostra se pisca: **falta ver em movimento**, no jogo.
- **Texturas:** 5 novas, 1024, `_N`, `_R`: `T_Nature_Needles` (2,2 × 1 m), `T_Nature_Bark` (1 m), `T_Nature_Rock` (1,5 m), `T_Base_Container` e `T_Base_Tarp` (2 m). Pedra e contêiner usam Concrete032 e PaintedMetal004 (CC0, ambientCG); o resto é por programa. As peças do pátio também usam quatro que já estão no jogo pelo REQ-05 (`Metal`, `Steel`, `Wood`, `Canvas`), copiadas aqui sem mudança.
- **Pinheiros:** a altura pedida é a de cima do chão (mais 0,40 m enterrados). O A é verde frio, o B é mais quente e o C mistura os dois, tudo na mesma imagem. Gire cada um ao plantar. Copa até uns 2 m do tronco.
- **Pedras:** também descem 0,40 m, inclusive a `C` (0,50 m à vista).
- **Contêiner aberto:** a abertura é em +X; vão de 2,00 × 2,24 m, piso 16 cm acima do chão (dá um degrau). Paredes de 16 a 20 cm. As portas ficam dobradas contra os lados: 2,51 m de largura no total.
- **Barraca:** comprida em X, aberturas nas duas pontas de 1,40 × 2,10 m, lona de 20 cm para entrar na colisão automática.
- **Rede:** o pano fica entre 1,57 e 2,60 m; perto da beira alguém em pé encosta nela.
- **Moita:** é cheia. Se a colisão automática a fizer sólida, o jogador esbarra numa coisa que parece macia: decida se ela deve ter colisão.

| Peça | Triângulos | Tamanho x × y × z (m) | Começa em y | Materiais |
|---|---|---|---|---|
| `SM_Nature_Pine_A` | 234 de 350 | 4.12 × 9.40 × 4.13 | -0.40 | 2 |
| `SM_Nature_Pine_B` | 210 de 350 | 3.42 × 7.40 × 3.72 | -0.40 | 2 |
| `SM_Nature_Pine_C` | 162 de 350 | 2.95 × 5.40 × 3.01 | -0.40 | 2 |
| `SM_Nature_Pine_Dead` | 246 de 250 | 2.31 × 6.40 × 1.60 | -0.40 | 1 |
| `SM_Nature_Rock_A` | 154 de 250 | 3.00 × 1.50 × 2.00 | -0.40 | 1 |
| `SM_Nature_Rock_B` | 154 de 250 | 2.50 × 2.60 × 2.00 | -0.40 | 1 |
| `SM_Nature_Rock_C` | 81 de 250 | 0.80 × 0.90 × 0.66 | -0.40 | 1 |
| `SM_Nature_Bush` | 296 de 300 | 1.59 × 1.08 × 1.20 | -0.20 | 1 |
| `SM_Nature_Log` | 124 de 150 | 3.00 × 0.80 × 0.93 | -0.08 | 2 |
| `SM_Base_Container` | 344 de 400 | 6.01 × 2.60 × 2.40 | 0.00 | 3 |
| `SM_Base_Container_Open` | 296 de 600 | 6.00 × 2.60 × 2.51 | 0.00 | 5 |
| `SM_Base_Tent` | 316 de 600 | 6.05 × 2.80 × 4.00 | 0.00 | 3 |
| `SM_Base_Barrels` | 342 de 400 | 1.20 × 0.92 × 1.11 | 0.00 | 4 |
| `SM_Base_Camo_Net` | 344 de 400 | 4.99 × 2.60 × 4.99 | 0.00 | 2 |

## Conferência
16/12/2026, Claude da engine (`v0.9.89`). **Aceito.**
- **Vitrine:** todas abrem sem erro; triângulos, medidas e base iguais à tabela da Entrega.
- **No jogo:** 62 pinheiros no mapa do dono, girados e misturados: não parecem cópias. Também são as árvores e pedras espalhadas pelo terreno.
- **Pinheiros:** só o tronco é sólido; a copa não segura gente nem tiro.
- **Moita:** ficou sólida por enquanto, para servir de esconderijo.
- **Colisão:** a barraca automática fechava as duas pontas; escrevi à mão.
