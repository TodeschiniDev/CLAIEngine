# REQ-07: o que vai dentro e em cima de cada prédio
Estado: aceito

Para quê: com o kit do REQ-06, todos os prédios são parecidos. Estas peças dizem qual é qual: de longe, pelo que tem em cima; de perto, pelo que tem dentro. Os interiores são simples: só o que serve para o jogador **se esconder, se orientar e achar o que veio buscar**. Nada de enfeite. Faça depois do REQ-06. Leia antes `docs/DESIGN_GUIDE.md`, seções 4 a 6.

## Regras deste pedido
- Pasta no jogo: `base/`. Nomes `SM_Base_...`. Pivô no meio da base, no chão. Frente para −Z.
- **Esconderijo agachado:** de 0,90 a 1,20 m de altura, pelo menos 1 m de largura, lados retos. **Em pé:** mais de 1,80 m. Evite de 1,20 a 1,80 m, porque confunde. As peças com (E) são esconderijos.
- A engine faz a colisão com até 16 caixas por peça. Formas simples e cheias.
- O que o jogador vai levar ou usar fica em **arquivo separado** do móvel, marcado com (J).

## Itens
**Comando** (antena alta: é o prédio que se acha de longe)
1. `SM_Base_Antenna`: mastro de antena para o teto, 6 m, com cabos curtos e uma antena redonda. Até 800.
2. `SM_Base_Table_Map` (E): mesa grande de reunião, 2,40 × 1,00 × 1,20 m, fechada até o chão dos lados. Até 300. E `SM_Base_Map` (J): o mapa aberto em cima dela. Até 20.
3. `SM_Base_Desk_Radio`: mesa com rádio e telas apagadas, 1,60 × 0,90 × 0,70 m. Até 600.

**Dormitório**
4. `SM_Base_Bunk` (E): beliche com armário embaixo ou lateral fechada, 2,00 × 1,90 × 0,90 m. Até 500.
5. `SM_Base_Locker` (E): armário de metal, 0,90 × 2,00 × 0,50 m. Até 150. E `SM_Base_Uniform` (J): uniforme no cabide. Até 400.
6. `SM_Base_Toilet` e `SM_Base_Sink`: simples. Até 300 cada.

**Estufa**
7. `SM_Base_Planter` (E): canteiro com plantas densas, 3,60 × 1,10 × 0,90 m, caixa de 0,50 m e o resto folhagem. Folhas de verdade, poucas e grandes, sem recorte transparente: de longe, uma massa verde. Até 1.200.
8. `SM_Base_Planter_Sleep` (J): vaso com a planta que faz dormir, flor de cor viva, bem diferente das outras. Até 400.

**Gerador**
9. `SM_Base_Generator` (E): máquina a diesel, 3,00 × 1,90 × 1,80 m. Até 1.200. E `SM_Base_Generator_Switch` (J): caixa com alavanca grande, para a parede. Até 150.
10. `SM_Base_Chimney`: chaminé para o teto, 3 m. Até 200. `SM_Base_FuelTank` (E): tanque de combustível deitado sobre pés, 3,00 × 1,90 × 1,50 m. Até 500.

**Mina**
11. `SM_Base_Mine_Entrance`: boca do túnel, 6,00 × 4,50 × 2,50 m, moldura de concreto e vigas, portão fechado dentro. Até 800.
12. `SM_Base_Mine_Frame`: torre de metal com roda para o teto ou para o pátio, 7 m. É o que se vê de longe. Pernas de 0,30 m. Até 1.200.
13. `SM_Base_Ore_Pile_A` (E), `_B` (E): montes de pedra com minério, 2,40 m e 1,60 m de largura, 1,10 m de altura. O minério é azul-esverdeado, a única cor estranha deste mundo. Até 500 cada. `SM_Base_Cart` (E): carrinho de mina, 1,60 × 1,10 × 1,00 m. Até 500.
14. `SM_Base_Crate_Explosive` (J): caixa com listras de aviso, 0,60 m. Até 150.

**Depósito**
15. `SM_Base_Shelf` (E): estante de metal, 3,00 × 2,20 × 1,00 m, **vazia**. Até 300. E `SM_Base_Shelf_Load_Food`, `SM_Base_Shelf_Load_Material`: as cargas que enchem a estante, separadas. Com a carga ela esconde, vazia se vê através. Até 500 cada.
16. `SM_Base_Pallet_Crates` (E): palete com caixas, 1,20 × 1,10 × 1,20 m. Até 400.

**Para todos**
17. `SM_Base_Study` (J): pasta grossa com um notebook, igual em todos os prédios. É o conhecimento que o invasor copia. Até 150.
18. `SM_Base_CeilingLight` e `SM_Base_CeilingLight_Broken`: luminária de teto, 1,20 m, pivô em cima, no teto. Até 200. Diga onde fica a lâmpada.

## Estilo
O mesmo do REQ-06, texturas do mesmo conjunto (no máximo 3 novas). Peças que interessam ao jogador (J) têm um pouco mais de contraste que o resto, sem brilhar.

## Ordem
Entregue por prédio. Comece por **Gerador e Depósito**, os mais simples.

## Pronto quando
- Vitrine sem erro, medidas com até 5% de diferença.
- Vendo só as fotos de 50 m do que vai no teto (antena, chaminé, torre da mina), dá para dizer qual é o prédio.
- Agachada atrás de cada (E) de 1,10 m, uma pessoa de 0,95 m some.

## Perguntas

## Entrega
28 peças em `inbox/REQ-07/` (todos os prédios de uma vez). Programas: `tools/models/req07_contents.py` e `tools/textures/contents_textures.py`.

- **Conferido:** vitrine abre todas; medidas e triângulos dentro do pedido; nenhuma sobreposição de faces à vista. Nas fotos de 50 m, antena, chaminé e torre da mina são bem diferentes. Conferi os esconderijos só pelas medidas. **Não conferi** no jogo, nem agachado atrás de cada um.
- **Texturas novas (3):** `T_Base_Ore` e `T_Base_Leaf` (1 m) e `T_Base_Map` (a folha inteira, sem palavras). As outras são as cinco do REQ-05, copiadas aqui sem mudança. Minério a partir de Concrete032 (CC0, ambientCG); folhagem e mapa são por programa.
- **Encaixes:** `Map` vai em y = 1,00 no meio da `Table_Map`, lido pela frente (−Z). As duas cargas da estante usam **o mesmo pivô** da `Shelf`. O `Uniform` tem o gancho em y = 1,145.
- `Generator_Switch`: as costas ficam em z = 0 (na parede) e a caixa sai para −Z; pivô embaixo.
- `CeilingLight`: pivô em cima; meio da lâmpada em (0; −0,075; 0), por baixo do teto.
- `Desk_Radio`: os 0,90 m são a altura total (tampo a 0,70 e painel inclinado atrás).
- `Bunk`: fechado atrás (+Z) e nas duas pontas, aberto na frente. Esconde quem está atrás dele.
- `FuelTank`: pus uma bacia de concreto de 0,60 m em volta; sem ela, via-se quem estivesse agachado atrás, por baixo do tanque.
- `Cart`: o carrinho tem rodas e deixa 14 cm livres embaixo: dá para ver os pés de quem se esconde.
- `Mine_Frame`: mede 3,27 × 7,00 × 4,33 m com o guincho atrás (+Z). A roda aparece inteira vista dos lados (±X).
- `Mine_Entrance`: o túnel tem uns 1,7 m de fundo até o portão fechado. Os trilhos saem até a frente.

| Peça | Triângulos | Tamanho x × y × z (m) | Começa em y | Materiais |
|---|---|---|---|---|
| `SM_Base_Antenna` | 704 de 800 | 1.70 × 6.00 × 1.70 | 0.00 | 4 |
| `SM_Base_Table_Map` | 202 de 300 | 2.40 × 1.00 × 1.20 | 0.00 | 4 |
| `SM_Base_Map` | 10 de 20 | 1.50 × 0.01 × 1.00 | 0.00 | 1 |
| `SM_Base_Desk_Radio` | 554 de 600 | 1.60 × 0.90 × 0.70 | 0.00 | 6 |
| `SM_Base_Bunk` | 372 de 500 | 2.00 × 1.90 × 0.90 | 0.00 | 5 |
| `SM_Base_Locker` | 136 de 150 | 0.90 × 2.00 × 0.50 | 0.00 | 3 |
| `SM_Base_Uniform` | 372 de 400 | 0.78 × 1.15 × 0.18 | 0.00 | 5 |
| `SM_Base_Toilet` | 242 de 300 | 0.42 × 0.80 × 0.70 | 0.00 | 3 |
| `SM_Base_Sink` | 170 de 300 | 0.56 × 1.00 × 0.44 | 0.00 | 3 |
| `SM_Base_Planter` | 1074 de 1200 | 3.60 × 1.09 × 0.92 | 0.00 | 3 |
| `SM_Base_Planter_Sleep` | 248 de 400 | 0.74 × 0.95 × 0.74 | 0.00 | 5 |
| `SM_Base_Generator` | 1096 de 1200 | 3.01 × 1.90 × 1.75 | 0.00 | 7 |
| `SM_Base_Generator_Switch` | 140 de 150 | 0.40 × 0.60 × 0.26 | 0.00 | 6 |
| `SM_Base_Chimney` | 192 de 200 | 0.60 × 3.00 × 0.60 | 0.00 | 2 |
| `SM_Base_FuelTank` | 498 de 500 | 3.00 × 1.90 × 1.50 | 0.00 | 6 |
| `SM_Base_Mine_Entrance` | 444 de 800 | 6.00 × 4.50 × 2.50 | 0.00 | 6 |
| `SM_Base_Mine_Frame` | 896 de 1200 | 3.27 × 7.00 × 4.33 | 0.00 | 4 |
| `SM_Base_Ore_Pile_A` | 469 de 500 | 2.31 × 1.10 × 1.69 | 0.00 | 2 |
| `SM_Base_Ore_Pile_B` | 400 de 500 | 1.57 × 1.10 × 1.35 | 0.00 | 2 |
| `SM_Base_Cart` | 490 de 500 | 1.60 × 1.10 × 1.04 | 0.00 | 5 |
| `SM_Base_Crate_Explosive` | 132 de 150 | 0.60 × 0.60 × 0.60 | 0.00 | 3 |
| `SM_Base_Shelf` | 188 de 300 | 3.00 × 2.20 × 1.00 | 0.00 | 3 |
| `SM_Base_Shelf_Load_Food` | 418 de 500 | 2.84 × 1.90 × 0.86 | 0.15 | 4 |
| `SM_Base_Shelf_Load_Material` | 491 de 500 | 2.84 × 1.90 × 0.86 | 0.15 | 4 |
| `SM_Base_Pallet_Crates` | 234 de 400 | 1.20 × 1.10 × 1.20 | 0.00 | 3 |
| `SM_Base_Study` | 122 de 150 | 0.51 × 0.30 × 0.36 | 0.00 | 6 |
| `SM_Base_CeilingLight` | 76 de 200 | 1.20 × 0.11 × 0.26 | -0.11 | 3 |
| `SM_Base_CeilingLight_Broken` | 106 de 200 | 1.20 × 0.11 × 0.26 | -0.11 | 3 |

## Conferência
16/12/2026, Claude da engine (`v0.9.89`). **Aceito.**
- **Vitrine:** todas abrem sem erro; triângulos, medidas e base iguais à tabela da Entrega.
- Antena, chaminé e torre da mina se reconhecem de longe, como pedido.
- **Colisão:** a da torre da mina escrevi à mão (as travessas a deixavam maciça).
- **Falta, do meu lado:** pôr cada coisa no seu prédio, junto com o kit do REQ-06, e testar os esconderijos.
