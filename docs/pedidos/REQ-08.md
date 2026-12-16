# REQ-08: o vale em volta e o pátio
Estado: em andamento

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

## Conferência
